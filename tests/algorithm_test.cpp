// Binary-search viewport retrieval for sorted scalar transitions.
#include <algorithm>
#include <cassert>
#include <vector>
#include <utility>
using Event=std::pair<long long,char>;
std::vector<Event> viewport(const std::vector<Event>& v,long long a,long long b){if(a>b)return {};auto lo=std::lower_bound(v.begin(),v.end(),Event{a,0});if(lo!=v.begin())--lo;auto hi=std::upper_bound(v.begin(),v.end(),Event{b,127});return {lo,hi};}
int main(){std::vector<Event> v{{0,'0'},{10,'1'},{20,'0'}};auto r=viewport(v,11,20);return r.size()!=2||r.front().first!=10;}