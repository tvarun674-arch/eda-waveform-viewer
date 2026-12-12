#include <QtWidgets>
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <vector>
#include <stdexcept>
using Time=long long;
struct Event{Time t;std::string value;};
struct Signal{std::string name,id;};
struct Trace{
 std::vector<Signal> signals;std::map<std::string,std::vector<Event>> data;Time end=0;
 static Trace parse(std::istream& in){
 Trace r;std::vector<std::string> scope;std::string s;Time t=0;
 while(in>>s){
 if(s=="$scope"){std::string type,name;in>>type>>name;scope.push_back(name);while(in>>s&&s!="$end"){}}
 else if(s=="$upscope"){if(!scope.empty())scope.pop_back();while(in>>s&&s!="$end"){}}
 else if(s=="$var"){std::string type,width,id,name;in>>type>>width>>id>>name;std::string full;for(auto& p:scope)full+=p+".";r.signals.push_back({full+name,id});r.data[id];while(in>>s&&s!="$end"){}}
 else if(s=="$dumpvars"||s=="$dumpall"||s=="$dumpon"||s=="$dumpoff"||s=="$end"){}
 else if(s[0]=='$'){while(in>>s&&s!="$end"){}}
 else if(s[0]=='#'){Time next=std::stoll(s.substr(1));if(next<t||next<0)throw std::runtime_error("Nonmonotonic timestamp");t=next;r.end=t;}
 else {std::string id,value;if(s[0]=='b'||s[0]=='B'||s[0]=='r'||s[0]=='R'){value=s.substr(1);in>>id;}else if(std::string("01xXzZ").find(s[0])!=std::string::npos){value=s.substr(0,1);id=s.substr(1);}else continue;
 auto it=r.data.find(id);if(it!=r.data.end())it->second.push_back({t,value});}
 }return r;}
};
auto at(const std::vector<Event>& v,Time t){return std::upper_bound(v.begin(),v.end(),t,[](Time x,const Event& e){return x<e.t;});}
class Wave:public QAbstractScrollArea{
public:Trace trace;std::vector<size_t> rows;double start=0,span=100;
 Wave(){setMouseTracking(true);connect(verticalScrollBar(),&QScrollBar::valueChanged,this,[this]{viewport()->update();});}
 void filter(QString q){rows.clear();for(size_t i=0;i<trace.signals.size();++i)if(QString::fromStdString(trace.signals[i].name).contains(q,Qt::CaseInsensitive))rows.push_back(i);resizeRows();viewport()->update();}
 void resizeRows(){verticalScrollBar()->setRange(0,std::max(0,int(rows.size())-std::max(1,viewport()->height()/32)));verticalScrollBar()->setPageStep(std::max(1,viewport()->height()/32));}
 void resizeEvent(QResizeEvent* e)override{QAbstractScrollArea::resizeEvent(e);resizeRows();}
 void wheelEvent(QWheelEvent* e)override{if(e->modifiers()&Qt::ControlModifier){span=std::clamp(span*(e->angleDelta().y()>0?0.7:1.4),1.0,std::max(1.0,double(trace.end)+1));start=std::clamp(start,0.0,std::max(0.0,double(trace.end)-span));viewport()->update();}else if(e->modifiers()&Qt::ShiftModifier){start=std::clamp(start-e->angleDelta().y()*span/600,0.0,std::max(0.0,double(trace.end)-span));viewport()->update();}else QAbstractScrollArea::wheelEvent(e);}
 void paintEvent(QPaintEvent*)override{
 QPainter p(viewport());p.fillRect(viewport()->rect(),QColor("#17212e"));int w=viewport()->width(),h=viewport()->height(),left=220;if(w<=left)return;
 p.setPen(QColor("#a9b8c9"));p.drawText(8,18,QString("Time %1 — %2").arg(start).arg(start+span));
 for(int j=0;j<(h-24)/32+1;++j){size_t row=size_t(verticalScrollBar()->value()+j);if(row>=rows.size())break;auto& s=trace.signals[rows[row]];auto& v=trace.data.at(s.id);int y=24+j*32;p.setPen(QColor("#b9c8d8"));p.drawText(QRect(6,y,left-12,30),Qt::AlignVCenter,QString::fromStdString(s.name));
 // Sample at pixel boundaries: bounded drawing work independent of event count.
 auto it=at(v,Time(start));std::string prev;int prevY=y+16;
 for(int x=left;x<w;++x){Time t=Time(start+span*(x-left)/(w-left));it=at(v,t);std::string val=it==v.begin()?"x":std::prev(it)->value;int yy=val=="1"?y+5:val=="0"?y+25:y+16;p.setPen(val=="x"||val=="z"||val=="X"||val=="Z"?QColor("#f0ad4e"):QColor("#5de0bd"));if(x>left){p.drawLine(x-1,prevY,x,prevY);if(val!=prev)p.drawLine(x,prevY,x,yy); auto before=at(v,Time(start+span*(x-left-1)/(w-left))); if(it-before>1){p.setPen(QColor("#f0ad4e"));p.drawLine(x,y+5,x,y+25);}}prev=val;prevY=yy;}
 p.setPen(QColor("#344255"));p.drawLine(0,y+31,w,y+31);
 }}
};
int tests(){std::istringstream in("$scope module top $end $var wire 1 ! clk $end $var wire 4 # bus $end $upscope $end $enddefinitions $end #0 $dumpvars 0! b0011 # $end #10 1! #20 x!");auto t=Trace::parse(in);if(t.signals.size()!=2||t.signals[0].name!="top.clk"||t.data.at("!").size()!=3||t.data.at("#")[0].value!="0011"||t.end!=20)return 1;auto& v=t.data.at("!");if(at(v,-1)!=v.begin()||std::prev(at(v,10))->value!="1"||std::prev(at(v,99))->value!="x")return 2;try{std::istringstream bad("#10 #2");Trace::parse(bad);return 3;}catch(const std::runtime_error&){}return 0;}
int bench(){std::vector<Event> v;auto a=std::chrono::steady_clock::now();for(int i=0;i<1000000;++i)v.push_back({i*2LL,i%2?"1":"0"});auto b=std::chrono::steady_clock::now();long long sum=0;for(int i=0;i<100000;++i)sum+=std::prev(at(v,i*17LL))->t;auto c=std::chrono::steady_clock::now();std::cout<<"events,queries,build_ms,query_ms,checksum\n"<<v.size()<<",100000,"<<std::chrono::duration_cast<std::chrono::milliseconds>(b-a).count()<<","<<std::chrono::duration_cast<std::chrono::milliseconds>(c-b).count()<<","<<sum<<"\n";return sum==0;}
int main(int argc,char**argv){if(argc>1&&std::string(argv[1])=="--test")return tests();if(argc>1&&std::string(argv[1])=="--benchmark")return bench();QApplication app(argc,argv);QMainWindow win;auto* root=new QWidget;auto* layout=new QVBoxLayout(root);auto* bar=new QHBoxLayout;auto* open=new QPushButton("Open VCD");auto* search=new QLineEdit;search->setPlaceholderText("Filter hierarchical signals");auto* fit=new QPushButton("Fit");auto* wave=new Wave;bar->addWidget(open);bar->addWidget(search);bar->addWidget(fit);layout->addLayout(bar);layout->addWidget(new QLabel("Ctrl + wheel: zoom | Shift + wheel: pan | Wheel: scroll signals"));layout->addWidget(wave);win.setCentralWidget(root);QObject::connect(search,&QLineEdit::textChanged,wave,[wave](QString q){wave->filter(q);});QObject::connect(fit,&QPushButton::clicked,wave,[wave]{wave->start=0;wave->span=std::max(1.0,double(wave->trace.end));wave->viewport()->update();});QObject::connect(open,&QPushButton::clicked,wave,[&]{auto path=QFileDialog::getOpenFileName(&win,"Open VCD",{},"VCD (*.vcd);;All files (*)");if(path.isEmpty())return;try{std::ifstream f(path.toStdString());if(!f)throw std::runtime_error("Cannot open file");wave->trace=Trace::parse(f);wave->start=0;wave->span=std::max(1.0,double(wave->trace.end));wave->filter(search->text());}catch(const std::exception& e){QMessageBox::critical(&win,"VCD error",e.what());}});win.resize(1100,700);win.setWindowTitle("EDA Waveform Explorer");win.show();return app.exec();}
