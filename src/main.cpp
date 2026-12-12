#include <QtWidgets>
#include <fstream>
#include <map>
#include <vector>
#include <sstream>
using Trace=std::map<std::string,std::vector<std::pair<long long,char>>>;
Trace parse(std::istream& in){Trace t; std::string s; long long time=0; while(std::getline(in,s)){if(s.empty())continue;if(s[0]=='#')time=std::stoll(s.substr(1));else if(std::string("01xzXZ").find(s[0])!=std::string::npos && s.size()>1)t[s.substr(1)].push_back({time,s[0]});}return t;}
int main(int argc,char**argv){if(argc>1&&std::string(argv[1])=="--test"){std::istringstream s("#0\n0!\n#10\n1!\n");return parse(s)["!"].size()!=2;} QApplication app(argc,argv); QGraphicsScene scene; QGraphicsView view(&scene); auto path=QFileDialog::getOpenFileName(nullptr,"Open scalar VCD"); if(path.isEmpty())return 0;std::ifstream f(path.toStdString());int y=0;for(auto& [id,v]:parse(f)){scene.addText(QString::fromStdString(id))->setPos(0,y);for(size_t i=0;i<v.size();++i){double x=80+v[i].first;double h=y+(v[i].second=='1'?0:20);double end=i+1<v.size()?80+v[i+1].first:x+20;scene.addLine(x,h,end,h);if(i+1<v.size())scene.addLine(end,h,end,y+(v[i+1].second=='1'?0:20));}y+=40;}view.setDragMode(QGraphicsView::ScrollHandDrag);view.resize(1000,600);view.show();return app.exec();}