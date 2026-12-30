#include <SPI.h>
#include <SD.h>
#include <M5Cardputer.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <Preferences.h>
#include <AudioFileSourceSD.h>
#include <AudioGeneratorMP3.h>
#include <AudioGeneratorWAV.h>
#include <AudioOutput.h>
#include <mbedtls/base64.h>
#include <ArduinoJson.h>
#include <SPI.h>
#include <SD.h>
#include <vector>
#include <map>
#define CAP 1048576
#define KEYCOL TFT_MAGENTA
// patched by the web app: marker followed by the project JSON
static const char PROG[CAP] __attribute__((used))="@@CARDPROG@@";
typedef JsonVariantConst J;
struct Sp{String name;J g;double x,y,dir,size;int cos=0,bd=0;bool vis=true,stage=false;String say;};
M5Canvas frame(&M5Cardputer.Display); bool dirty=true;
struct Mon{String name;bool list;int x,y;bool on;};
std::vector<Mon> mons;
struct V{String s;double n=0;bool num=false;
  V(){} V(double d):n(d),num(true){} V(const String&x):s(x){} V(const char*x):s(x){}
  double d()const{return num?n:strtod(s.c_str(),0);}
  String str()const{if(!num)return s; if(n==floor(n)&&fabs(n)<1e15){char b[32];snprintf(b,32,"%.0f",n);return b;} char b[32];snprintf(b,32,"%.10g",n);return b;}
  bool b()const{if(num)return n!=0;String l=s;l.toLowerCase();return !(l==""||l=="0"||l=="false");}
};
struct Th{J hat,body;int target;volatile bool live=false,kill=false;};
JsonDocument doc; std::vector<Th*> th; std::map<String,V> vars;
SemaphoreHandle_t mx; String lastKey,typed; std::vector<String> down; uint32_t t0;
void startHats(const char*type,const char*field,const String&val,std::vector<Th*>*out=nullptr);
bool nap(Th*t,uint32_t ms){xSemaphoreGive(mx);vTaskDelay(pdMS_TO_TICKS(ms<1?1:ms));xSemaphoreTake(mx,portMAX_DELAY);return !t->kill;}
bool held(String k){k.toLowerCase();if(k=="any")return !down.empty();for(auto&d:down)if(d==k)return true;return false;}
M5Canvas cv(&M5Cardputer.Display); int base=1; bool restart=false,sdOk=false;
// draw off screen; loop() shows each finished frame, so animations do not flicker
void canvas(){cv.deleteSprite();cv.setColorDepth(8);cv.createSprite(M5Cardputer.Display.width(),M5Cardputer.Display.height());cv.fillScreen(KEYCOL);
 frame.deleteSprite();frame.setColorDepth(16);frame.createSprite(cv.width(),cv.height());dirty=true;}
void rotate(int quarter){M5Cardputer.Display.setRotation((base+quarter)&3);M5Cardputer.Display.fillScreen(0);float s=cv.getTextSizeX();canvas();cv.setTextSize(s);}
bool osMode=false;
struct Note{int f,ms;};
std::vector<Note> notes; size_t noteAt=0; uint32_t noteEnd=0; int volume=50;
int sfx(String n){n.toLowerCase();
 if(n=="beep"){notes={{880,120}};noteAt=0;noteEnd=0;int t=0;for(auto&x:notes)t+=x.ms;return t;}
 if(n=="boop"){notes={{440,120}};noteAt=0;noteEnd=0;int t=0;for(auto&x:notes)t+=x.ms;return t;}
 if(n=="zap"){notes={{1500,30},{900,30},{500,30},{250,60}};noteAt=0;noteEnd=0;int t=0;for(auto&x:notes)t+=x.ms;return t;}
 if(n=="bounce"){notes={{300,40},{600,40}};noteAt=0;noteEnd=0;int t=0;for(auto&x:notes)t+=x.ms;return t;}
 if(n=="levelup"){notes={{523,80},{659,80},{784,80},{1047,80},{1319,200}};noteAt=0;noteEnd=0;int t=0;for(auto&x:notes)t+=x.ms;return t;}
 if(n=="gameover"){notes={{392,200},{330,200},{262,200},{196,400}};noteAt=0;noteEnd=0;int t=0;for(auto&x:notes)t+=x.ms;return t;}
 if(n=="start"){notes={{523,100},{523,100},{784,250}};noteAt=0;noteEnd=0;int t=0;for(auto&x:notes)t+=x.ms;return t;}
 if(n=="pickup"){notes={{700,40},{1100,60}};noteAt=0;noteEnd=0;int t=0;for(auto&x:notes)t+=x.ms;return t;}
 if(n=="bonus"){notes={{1047,60},{1319,60},{1568,60},{2093,150}};noteAt=0;noteEnd=0;int t=0;for(auto&x:notes)t+=x.ms;return t;}
 if(n=="error"){notes={{200,150},{150,250}};noteAt=0;noteEnd=0;int t=0;for(auto&x:notes)t+=x.ms;return t;}
 if(n=="success"){notes={{659,100},{988,200}};noteAt=0;noteEnd=0;int t=0;for(auto&x:notes)t+=x.ms;return t;}
 if(n=="siren"){notes={{600,150},{800,150},{600,150},{800,150}};noteAt=0;noteEnd=0;int t=0;for(auto&x:notes)t+=x.ms;return t;}
 if(n=="phone"){notes={{1400,60},{1100,60},{1400,60},{1100,60},{1400,60},{1100,60}};noteAt=0;noteEnd=0;int t=0;for(auto&x:notes)t+=x.ms;return t;}
 if(n=="doorbell"){notes={{659,300},{523,400}};noteAt=0;noteEnd=0;int t=0;for(auto&x:notes)t+=x.ms;return t;}
 if(n=="tick"){notes={{1000,20},{0,180},{1000,20}};noteAt=0;noteEnd=0;int t=0;for(auto&x:notes)t+=x.ms;return t;}
 if(n=="drum"){notes={{120,60},{90,90}};noteAt=0;noteEnd=0;int t=0;for(auto&x:notes)t+=x.ms;return t;}
 if(n=="magic"){notes={{800,50},{1000,50},{1200,50},{1500,50},{1900,50},{2400,120}};noteAt=0;noteEnd=0;int t=0;for(auto&x:notes)t+=x.ms;return t;}
 if(n=="fall"){notes={{900,70},{700,70},{500,70},{350,70},{200,150}};noteAt=0;noteEnd=0;int t=0;for(auto&x:notes)t+=x.ms;return t;}
 if(n=="explosion"){notes={{180,60},{90,60},{140,60},{60,200}};noteAt=0;noteEnd=0;int t=0;for(auto&x:notes)t+=x.ms;return t;}
 if(n=="fanfare"){notes={{523,120},{523,120},{523,120},{698,400},{880,400}};noteAt=0;noteEnd=0;int t=0;for(auto&x:notes)t+=x.ms;return t;}
 notes=n=="coin"?std::vector<Note>{{988,80},{1319,200}}:n=="jump"?std::vector<Note>{{300,50},{450,50},{650,80}}:n=="laser"?std::vector<Note>{{1800,40},{1200,40},{700,40},{300,60}}:n=="hit"?std::vector<Note>{{200,80},{120,120}}:n=="win"?std::vector<Note>{{523,120},{659,120},{784,120},{1047,300}}:n=="lose"?std::vector<Note>{{400,150},{300,150},{200,350}}:n=="powerup"?std::vector<Note>{{400,60},{500,60},{650,60},{850,60},{1100,120}}:n=="alarm"?std::vector<Note>{{900,200},{600,200},{900,200},{600,200}}:n=="click"?std::vector<Note>{{2000,15}}:std::vector<Note>{{600,60}};
 noteAt=0;noteEnd=0;int t=0;for(auto&x:notes)t+=x.ms;return t;}
bool asking=false,usesG0=false; String answer,httpBody; int httpCode=0;
class Out:public AudioOutput{int16_t buf[3][1536];int n=0,i=0;
 public:bool begin()override{return true;}
 bool ConsumeSample(int16_t s[2])override{if(n<1536){buf[i][n++]=s[0];buf[i][n++]=s[1];return true;}flush();return false;}
 void flush()override{if(n){M5Cardputer.Speaker.playRaw(buf[i],n,hertz,true,1,0);i=(i+1)%3;n=0;}}
 bool stop()override{flush();return true;}};
Out out; AudioGenerator*gen=nullptr; AudioFileSourceSD*src=nullptr;
void stopFile(){if(gen){gen->stop();delete gen;delete src;gen=nullptr;src=nullptr;M5Cardputer.Speaker.stop(0);}}
bool sd(){if(!sdOk){SPI.begin(40,39,14,12);sdOk=SD.begin(12,SPI,25000000);}return sdOk;}
String path(String p){String r=p.startsWith("/")?p:"/"+p;if(sd()&&!SD.exists(r)&&SD.exists("/CraftOS"+r))return "/CraftOS"+r;return r;}
double accel(const String&a){float x=0,y=0,z=0;M5.Imu.getAccel(&x,&y,&z);return a=="x"?x:a=="y"?y:z;}
double loudness(){static int16_t buf[256];M5Cardputer.Speaker.end();M5Cardputer.Mic.begin();M5Cardputer.Mic.record(buf,256,16000);
  while(M5Cardputer.Mic.isRecording())delay(1);M5Cardputer.Mic.end();M5Cardputer.Speaker.begin();M5Cardputer.Speaker.setVolume(128);
  long t=0;for(int v:buf)t+=abs(v);return min(100.0,t/256/80.0);}
std::vector<Sp> sp; std::map<const char*,std::vector<uint8_t>> pics;
uint16_t colour(String c);
std::vector<uint8_t>*pic(J c){const char*s=c["image"]|(const char*)nullptr;if(!s)return nullptr;auto&v=pics[s];
 if(v.empty()){const char*b=strchr(s,',');if(!b)return nullptr;b++;size_t len=strlen(b),o=0;v.resize(len*3/4+4);mbedtls_base64_decode(v.data(),v.size(),&o,(const unsigned char*)b,len);v.resize(o);}
 return &v;}
std::map<String,std::vector<String>> lists;
void monitors(){
 frame.setTextSize(1);
 for(auto&m:mons){if(!m.on)continue;
  if(!m.list){String v=vars[m.name].str().substring(0,16);int a=frame.textWidth(m.name)+6,b=max(14,(int)frame.textWidth(v)+6);
   frame.fillRoundRect(m.x,m.y,a+b+2,13,3,frame.color565(225,230,240));frame.setTextColor(0);frame.setCursor(m.x+3,m.y+3);frame.print(m.name);
   frame.fillRoundRect(m.x+a,m.y+1,b,11,2,frame.color565(143,78,43));frame.setTextColor(0xFFFF);frame.setCursor(m.x+a+3,m.y+3);frame.print(v);}
  else{auto&l=lists[m.name];int rows=min((int)l.size(),8);frame.fillRoundRect(m.x,m.y,88,24+rows*10,3,frame.color565(225,230,240));
   frame.setTextColor(0);frame.setCursor(m.x+3,m.y+3);frame.print(m.name.substring(0,13));
   for(int i=0;i<rows;i++){frame.fillRoundRect(m.x+13,m.y+13+i*10,73,9,2,frame.color565(107,58,85));frame.setTextColor(0);frame.setCursor(m.x+3,m.y+14+i*10);frame.print(i+1);frame.setTextColor(0xFFFF);frame.setCursor(m.x+16,m.y+14+i*10);frame.print(l[i].substring(0,11));}
   frame.setTextColor(0);
   frame.setCursor(m.x+3,m.y+14+rows*10);frame.print("length "+String(l.size()));}
 }
}
void compose(){
 int W=frame.width(),H=frame.height();float k=min(W/180.0f,H/135.0f),ox=(W-180*k)/2,oy=(H-135*k)/2;
 frame.fillScreen(0);
 for(auto&s:sp)if(s.stage){J list=s.g["backdrops"];if(!list.size())continue;J b=list[s.bd%list.size()];
   frame.fillScreen(colour(b["color"]|"#ffffff"));auto p=pic(b);if(p)frame.drawPng(p->data(),p->size(),ox,oy,0,0,0,0,k*180/96,k*135/72);}
 cv.pushSprite(&frame,0,0,KEYCOL);
 for(auto&s:sp){if(s.stage||!s.vis)continue;J list=s.g["costumes"];if(!list.size())continue;J c=list[s.cos%list.size()];
   float x=ox+(s.x+240)*.375f*k,y=oy+(180-s.y)*.375f*k,r=max(2.0,9*k*s.size/100);auto p=pic(c);
   if(p)frame.drawPng(p->data(),p->size(),x-r,y-r,0,0,0,0,r/16,r/16);
   else{uint16_t col=colour(c["color"]|(s.g["color"]|"#ff9020"));if(!strcmp(c["shape"]|"","square"))frame.fillRect(x-r,y-r,2*r,2*r,col);else frame.fillCircle(x,y,r,col);}
   if(s.say.length()){frame.setTextSize(1);int tw=min((int)frame.textWidth(s.say)+6,W),bx=constrain((int)x-tw/2,0,W-tw),by=max(0,(int)(y-r-14));frame.fillRoundRect(bx,by,tw,12,3,0xFFFF);frame.setTextColor(0);frame.setCursor(bx+3,by+2);frame.print(s.say);}}
 monitors();
}
Sp*find(String n){for(auto&s:sp)if(s.name==n)return &s;return nullptr;}
void pickLook(int&cur,J list,V v){int n=list.size();if(!n)return;String t=v.str();
 for(int i=0;i<n;i++)if(t==(list[i]["name"]|"")){cur=i;return;}
 if(t.startsWith("next"))cur=(cur+1)%n;else if(t.startsWith("prev"))cur=(cur+n-1)%n;else cur=(((int)v.d()-1)%n+n)%n;}
bool touching(Sp&a,String w){double r=24*a.size/100;
 if(w=="edge"||w=="_edge_")return fabs(a.x)+r>=240||fabs(a.y)+r>=180;
 Sp*b=find(w);if(!b||!b->vis||!a.vis)return false;double q=r+24*b->size/100;return fabs(a.x-b->x)<q&&fabs(a.y-b->y)<q;}
uint16_t colour(String c){c.toLowerCase();uint32_t v=0xFFFFFF;
  if(c[0]=='#'){v=strtoul(c.c_str()+1,0,16);if(c.length()==4)v=((v&0xF00)*0x1100)|((v&0xF0)*0x110)|((v&0xF)*0x11);}
  else if(c=="black")v=0;else if(c=="red")v=0xFF0000;else if(c=="green")v=0x008000;else if(c=="blue")v=0x0000FF;else if(c=="yellow")v=0xFFFF00;else if(c=="orange")v=0xFFA500;else if(c=="purple")v=0x800080;else if(c=="gray"||c=="grey")v=0x808080;else if(c=="pink")v=0xFFC0CB;else if(c=="cyan")v=0x00FFFF;
  return M5Cardputer.Display.color565(v>>16,(v>>8)&255,v&255);}
V ev(J x,Th*t);
V hexc(uint32_t c){char b[8];snprintf(b,8,"#%06x",(unsigned)c);return V(String(b));}
double noteHz(String n){n.toUpperCase();if(!n.length())return 440;const char*names="C D EF G A B";const char*p=strchr(names,n[0]);if(!p||*p==' ')return 440;int semi=p-names,oct=4;unsigned i=1;if(n[i]=='#'){semi++;i++;}if(i<n.length())oct=n.substring(i).toInt();return 440*pow(2,(semi-9)/12.0+(oct-4));}
V in(J b,const char*k,Th*t){return ev(b["inputs"][k],t);}
String fld(J b,const char*k){return String(b["fields"][k]|"");}
V ev(J x,Th*t){
  if(x.isNull())return V("");
  String o=x["type"]|"";
  if(o=="literal"){J v=x["value"];if(v.is<const char*>())return V(v.as<const char*>());if(v.is<bool>())return V(v.as<bool>()?"true":"false");return V(v.as<double>());}
  auto N=[&](const char*k){return in(x,k,t).d();}; auto S=[&](const char*k){return in(x,k,t).str();}; auto B=[&](const char*k){return in(x,k,t).b();};
  auto Q=[](bool q){return V(q?"true":"false");};
  if(o=="operator_add")return V(N("NUM1")+N("NUM2"));
  if(o=="operator_subtract")return V(N("NUM1")-N("NUM2"));
  if(o=="operator_multiply")return V(N("NUM1")*N("NUM2"));
  if(o=="operator_divide")return V(N("NUM1")/N("NUM2"));
  if(o=="operator_mod"){double a=N("NUM1"),b=N("NUM2"),r=fmod(a,b);if(r/b<0)r+=b;return V(r);}
  if(o=="operator_round")return V(floor(N("NUM")+0.5));
  if(o=="operator_random"){String a=S("FROM"),b=S("TO");double p=atof(a.c_str()),q=atof(b.c_str()),l=min(p,q),h=max(p,q);
    if(a.indexOf('.')<0&&b.indexOf('.')<0)return V(l+(double)random((long)(h-l)+1));return V(l+(h-l)*(esp_random()/4294967295.0));}
  if(o=="operator_gt"||o=="operator_lt"||o=="operator_equals"){String a=S("OPERAND1"),b=S("OPERAND2");char*e1,*e2;double p=strtod(a.c_str(),&e1),q=strtod(b.c_str(),&e2);double c;
    if(a.length()&&b.length()&&!*e1&&!*e2)c=p-q;else{a.toLowerCase();b.toLowerCase();c=strcmp(a.c_str(),b.c_str());}
    return Q(o=="operator_gt"?c>0:o=="operator_lt"?c<0:c==0);}
  if(o=="operator_and")return Q(B("OPERAND1")&&B("OPERAND2"));
  if(o=="operator_or")return Q(B("OPERAND1")||B("OPERAND2"));
  if(o=="operator_not")return Q(!B("OPERAND"));
  if(o=="operator_join")return V(S("STRING1")+S("STRING2"));
  if(o=="operator_length")return V((double)S("STRING").length());
  if(o=="operator_letter_of"){String s=S("STRING");int i=(int)round(N("LETTER"))-1;return V(i>=0&&i<(int)s.length()?s.substring(i,i+1):String(""));}
  if(o=="operator_contains"){String a=S("STRING1"),b=S("STRING2");a.toLowerCase();b.toLowerCase();return Q(a.indexOf(b)>=0);}
  if(o=="operator_mathop"){double v=N("NUM"),r=PI/180;String f=fld(x,"FN");
    return V(f=="abs"?fabs(v):f=="floor"?floor(v):f=="ceiling"?ceil(v):f=="sqrt"?sqrt(v):f=="sin"?sin(v*r):f=="cos"?cos(v*r):f=="tan"?tan(v*r):f=="asin"?asin(v)/r:f=="acos"?acos(v)/r:f=="atan"?atan(v)/r:f=="ln"?log(v):f=="log"?log10(v):f=="e ^"?exp(v):pow(10,v));}
  Sp&me=sp[t->target];
  if(o=="motion_xposition")return V(me.x);
  if(o=="motion_yposition")return V(me.y);
  if(o=="motion_direction")return V(me.dir);
  if(o=="looks_size")return V(me.size);
  if(o=="sensing_touchingobject")return Q(touching(me,S("TOUCH")));
  if(o=="sensing_distanceto"){Sp*b=find(S("DIST"));return V(b?hypot(b->x-me.x,b->y-me.y):10000.0);}
  if(o=="sensing_answer")return V(answer);
  if(o=="sound_volume")return V((double)volume);
  if(o=="cardputer_battery")return V((double)M5Cardputer.Power.getBatteryLevel());
  if(o=="cardputer_button")return Q(M5Cardputer.BtnA.isPressed());
  if(o=="cardputer_wifi_status")return Q(WiFi.status()==WL_CONNECTED);
  if(o=="cardputer_http_response")return V(httpBody);
  if(o=="cardputer_http_status")return V((double)httpCode);
  if(o=="cardputer_file_playing")return Q(gen!=nullptr);
  if(o=="cardputer_recall")return [&]{Preferences q;q.begin("ccapp");return V(q.getString(S("NAME").substring(0,15).c_str(),""));}();
  if(o=="cardputer_random_colour")return hexc(random(0x1000000));
  if(o=="cardputer_rgb")return hexc((constrain((int)N("R"),0,255)<<16)|(constrain((int)N("G"),0,255)<<8)|constrain((int)N("B"),0,255));
  if(o=="cardputer_memory")return V((double)(ESP.getFreeHeap()/1024));
  if(o=="cardputer_ip")return V(WiFi.localIP().toString());
  if(o=="cardputer_signal")return V((double)WiFi.RSSI());
  if(o=="cardputer_min")return V(min(N("A"),N("B")));
  if(o=="cardputer_max")return V(max(N("A"),N("B")));
  if(o=="cardputer_power")return V(pow(N("A"),N("B")));
  if(o=="cardputer_clamp")return V(min(max(N("A"),N("B")),N("C")));
  if(o=="cardputer_distance")return V(hypot(N("C")-N("A"),N("D")-N("B")));
  if(o=="cardputer_upper")return [&]{String s=S("TEXT");s.toUpperCase();return V(s);}();
  if(o=="cardputer_lower")return [&]{String s=S("TEXT");s.toLowerCase();return V(s);}();
  if(o=="cardputer_replace")return [&]{String s=S("TEXT");s.replace(S("A"),S("B"));return V(s);}();
  if(o=="cardputer_reverse")return [&]{String s=S("TEXT"),o;for(int i=s.length()-1;i>=0;i--)o+=s[i];return V(o);}();
  if(o=="cardputer_dice")return V((double)(1+random(max(1L,(long)N("SIDES")))));
  if(o=="cardputer_coin_flip")return V(random(2)?"true":"false");
  if(o=="cardputer_between")return V(N("A")>=N("B")&&N("A")<=N("C")?"true":"false");
  if(o=="cardputer_starts")return [&]{String a=S("TEXT"),b=S("A");a.toLowerCase();b.toLowerCase();return V(a.startsWith(b)?"true":"false");}();
  if(o=="cardputer_ends")return [&]{String a=S("TEXT"),b=S("A");a.toLowerCase();b.toLowerCase();return V(a.endsWith(b)?"true":"false");}();
  if(o=="cardputer_word")return [&]{String s=S("TEXT"),w;s.trim();int k=N("NUM"),i=0,c=0;while(i<(int)s.length()){int j=s.indexOf(' ',i);if(j<0)j=s.length();if(j>i&&++c==k)return V(s.substring(i,j));i=j+1;}return V("");}();
  if(o=="cardputer_clock")return [&]{long s=max(0.0,N("SECS"));char b[16];snprintf(b,16,"%ld:%02ld",s/60,s%60);return V(String(b));}();
  if(o=="cardputer_zeros")return [&]{String s=String((long)lround(N("NUM")));while((int)s.length()<min(20,(int)N("LEN")))s="0"+s;return V(s);}();
  if(o=="cardputer_percent")return V(N("B")?floor(N("A")*100/N("B")+0.5):0.0);
  if(o=="cardputer_sign")return V((double)((N("A")>0)-(N("A")<0)));
  if(o=="sensing_lastkey_is"){auto norm=[](String k){k.toLowerCase();if(k==";")return String("up");if(k==".")return String("down");if(k==",")return String("left");if(k=="/")return String("right");if(k==" ")return String("space");return k;};
    return V(lastKey.length()&&norm(lastKey)==norm(S("KEY"))?"true":"false");}
  if(o.startsWith("data_")&&o!="data_variable"){auto&l=lists[fld(x,"LIST")];
    if(o=="data_lengthoflist")return V((double)l.size());
    if(o=="data_itemoflist"){int i=at(S("INDEX"),l.size());return V(i>=0&&i<(int)l.size()?l[i]:String(""));}
    if(o=="data_listcontents"){String r;for(auto&e:l){if(r.length())r+=" ";r+=e;}return V(r);}
    String w=S("ITEM");for(int i=0;i<(int)l.size();i++)if(l[i].equalsIgnoreCase(w))return o=="data_listcontainsitem"?Q(true):V((double)(i+1));
    return o=="data_listcontainsitem"?Q(false):V(0.0);}
  if(o=="data_variable")return vars[fld(x,"VAR")];
  if(o=="sensing_keypressed")return Q(held(S("KEY")));
  if(o=="sensing_timer")return V((millis()-t0)/1000.0);
  if(o=="cardputer_screen_width")return V((double)cv.width());
  if(o=="cardputer_screen_height")return V((double)cv.height());
  if(o=="cardputer_accel")return V(accel(fld(x,"AXIS")));
  if(o=="cardputer_shaken"){double a=accel("x"),b=accel("y"),c=accel("z");return Q(sqrt(a*a+b*b+c*c)>2.5);}
  if(o=="cardputer_mic_loudness"||o=="sensing_loudness")return V(floor(loudness()));
  if(o=="cardputer_sd_exists")return Q(sd()&&SD.exists(path(S("PATH"))));
  if(o=="cardputer_sd_read"){if(!sd())return V("no SD card");File f=SD.open(path(S("PATH")));String r;if(f){r=f.readString();f.close();}return V(r);}
  if(o=="cardputer_lastkey")return V(lastKey);
  if(o=="cardputer_typedtext")return V(typed);
  if(o=="cardputer_uptime")return V(millis()/1000.0);
  return V("");
}
bool isExt(String n,const char*e);
int at(const String&s,int n){if(s=="last")return n-1;if(s=="random"||s=="any")return n?random(n):-1;return (int)s.toInt()-1;}
bool playClip(const String&n){const char* volatile vp=PROG;const char*p=vp;p+=strlen(p)+1;
 while(*p){const char*name=p;p+=strlen(p)+1;uint32_t len;memcpy(&len,p,4);p+=4;if(n==name){M5Cardputer.Speaker.playWav((const uint8_t*)p,len,1,0,true);return true;}p+=len;}return false;}
bool run(J list,Th*t){
  auto&L=cv;
  for(J b:list.as<JsonArrayConst>()){
    if(t->kill)return false;
    String o=b["type"]|""; auto N=[&](const char*k){return in(b,k,t).d();}; auto S=[&](const char*k){return in(b,k,t).str();}; auto C=[&](){return in(b,"COND",t).b();};
    if(o.startsWith("motion_")||o.startsWith("looks_")||o.startsWith("cardputer_")||o.startsWith("data_"))dirty=true;
    Sp&me=sp[t->target];
    J s1=b["substacks"]["SUBSTACK"],s2=b["substacks"]["SUBSTACK2"];
    if(o=="control_forever"){while(true){if(!run(s1,t)||!nap(t,16))return false;}}
    else if(o=="control_repeat"){long n=lround(N("TIMES"));for(long i=0;i<n;i++)if(!run(s1,t)||!nap(t,16))return false;}
    else if(o=="control_repeat_until"){while(!C())if(!run(s1,t)||!nap(t,16))return false;}
    else if(o=="control_if"){if(C()&&!run(s1,t))return false;}
    else if(o=="control_if_else"){if(!run(C()?s1:s2,t))return false;}
    else if(o=="control_wait"){if(!nap(t,(uint32_t)max(0.0,N("DURATION")*1000)))return false;}
    else if(o=="control_wait_until"){while(!C())if(!nap(t,10))return false;}
    else if(o=="control_stop"){String w=fld(b,"OPTION");if(w=="all"){for(auto p:th)p->kill=true;M5Cardputer.Speaker.stop();}return false;}
    else if(o=="control_stop_other"){for(auto p:th)if(p!=t&&p->target==t->target)p->kill=true;}
    else if(o=="event_broadcast")startHats("event_whenbroadcastreceived","MSG",S("MSG"));
    else if(o=="event_broadcastandwait"){std::vector<Th*>w;startHats("event_whenbroadcastreceived","MSG",S("MSG"),&w);
      for(auto p:w)while(p!=t&&p->live)if(!nap(t,10))return false;}
    else if(o=="data_setvariableto")vars[fld(b,"VAR")]=in(b,"VALUE",t);
    else if(o=="data_changevariableby")vars[fld(b,"VAR")]=V(vars[fld(b,"VAR")].d()+N("VALUE"));
    else if(o=="sensing_resettimer")t0=millis();
    else if(o=="cardputer_screen_fill")L.fillScreen(colour(S("COLOR")));
    else if(o=="cardputer_draw_text"){L.setTextColor(colour(S("COLOR")));L.setCursor(N("X"),N("Y"));L.print(S("TEXT"));}
    else if(o=="cardputer_text_size")L.setTextSize(constrain((int)N("TSIZE"),1,4));
    else if(o=="cardputer_screen_pixel")L.drawPixel(N("X"),N("Y"),colour(S("COLOR")));
    else if(o=="cardputer_screen_line")L.drawLine(N("X"),N("Y"),N("X2"),N("Y2"),colour(S("COLOR")));
    else if(o=="cardputer_screen_rect"){int x=N("X"),y=N("Y"),w=N("W"),h=N("H");uint16_t c=colour(S("COLOR"));if(fld(b,"FILL")=="filled")L.fillRect(x,y,w,h,c);else L.drawRect(x,y,w,h,c);}
    else if(o=="cardputer_screen_circle"){int x=N("X"),y=N("Y"),r=N("R");uint16_t c=colour(S("COLOR"));if(fld(b,"FILL")=="filled")L.fillCircle(x,y,r,c);else L.drawCircle(x,y,r,c);}
    else if(o=="cardputer_screen_brightness")M5Cardputer.Display.setBrightness(constrain((int)(N("PERCENT")*2.55),0,255));
    else if(o=="cardputer_play_tone"){double f=N("FREQ"),s=max(0.0,N("SECS"));M5Cardputer.Speaker.tone(f,s*1000);if(!nap(t,s*1000))return false;}
    else if(o=="cardputer_start_tone")M5Cardputer.Speaker.tone(N("FREQ"));
    else if(o=="cardputer_stop_tone")M5Cardputer.Speaker.stop();
    else if(o=="cardputer_cleartyped")typed="";
    else if(o=="cardputer_big_text"){{float z=L.getTextSizeX();L.setTextSize(3);L.setTextColor(colour(S("COLOR")));L.drawString(S("TEXT"),N("X"),N("Y"));L.setTextSize(z);}}
    else if(o=="cardputer_ellipse"){L.fillEllipse(N("X"),N("Y"),fabs(N("W"))/2,fabs(N("H"))/2,colour(S("COLOR")));}
    else if(o=="cardputer_lives"){for(int i=0;i<min(10,(int)N("COUNT"));i++)L.fillCircle(N("X")+i*14,N("Y"),5,colour("#ff3040"));}
    else if(o=="cardputer_border"){for(int i=0;i<3;i++)L.drawRect(i,i,L.width()-2*i,L.height()-2*i,colour(S("COLOR")));}
    else if(o=="cardputer_centered_text"){L.setTextColor(colour(S("COLOR")));L.drawCenterString(S("TEXT"),L.width()/2,N("Y"));}
    else if(o=="cardputer_clear"){L.fillScreen(KEYCOL);}
    else if(o=="cardputer_bar"){{int x=N("X"),y=N("Y"),v=constrain((int)N("VALUE"),0,100);L.fillRect(x,y,102,10,colour("#222222"));L.drawRect(x,y,102,10,colour("#888888"));L.fillRect(x+1,y+1,v,8,colour("#2eae5b"));}}
    else if(o=="cardputer_triangle"){L.fillTriangle(N("X"),N("Y"),N("X2"),N("Y2"),N("X3"),N("Y3"),colour(S("COLOR")));}
    else if(o=="cardputer_button_box"){{int x=N("X"),y=N("Y");L.fillRoundRect(x,y,90,18,5,colour("#ff821e"));L.setTextColor(0);L.drawCenterString(S("TEXT"),x+45,y+5);}}
    else if(o=="cardputer_screen_off"){M5Cardputer.Display.setBrightness(0);}
    else if(o=="cardputer_screen_on"){M5Cardputer.Display.setBrightness(200);}
    else if(o=="cardputer_restart"){ESP.restart();}
    else if(o=="cardputer_store"){{Preferences q;q.begin("ccapp");q.putString(S("NAME").substring(0,15).c_str(),S("VALUE"));}}
    else if(o=="cardputer_note"){{double s=N("SECS");M5Cardputer.Speaker.tone(noteHz(S("NAME")),s*1000);if(!nap(t,s*1000))return false;}}
    else if(o=="data_showvariable"||o=="data_hidevariable"){for(auto&m:mons)if(!m.list&&m.name==fld(b,"VAR"))m.on=o=="data_showvariable";}
    else if(o=="data_showlist"||o=="data_hidelist"){for(auto&m:mons)if(m.list&&m.name==fld(b,"LIST"))m.on=o=="data_showlist";}
    else if(o=="data_addtolist"){auto&l=lists[fld(b,"LIST")];if(l.size()<200)l.push_back(S("ITEM"));}
    else if(o=="data_deletealloflist")lists[fld(b,"LIST")].clear();
    else if(o=="data_deleteoflist"){auto&l=lists[fld(b,"LIST")];String w=S("INDEX");if(w=="all")l.clear();else{int i=at(w,l.size());if(i>=0&&i<(int)l.size())l.erase(l.begin()+i);}}
    else if(o=="data_insertatlist"){auto&l=lists[fld(b,"LIST")];String w=S("INDEX");int i=w=="last"?l.size():at(w,l.size()+1);if(i>=0&&i<=(int)l.size()&&l.size()<200)l.insert(l.begin()+i,S("ITEM"));}
    else if(o=="data_replaceitemoflist"){auto&l=lists[fld(b,"LIST")];int i=at(S("INDEX"),l.size());if(i>=0&&i<(int)l.size())l[i]=S("ITEM");}
    else if(o=="motion_movesteps"){double n=N("STEPS");me.x+=sin(me.dir*PI/180)*n;me.y+=cos(me.dir*PI/180)*n;}
    else if(o=="motion_gotoxy"){me.x=N("PX");me.y=N("PY");}
    else if(o=="motion_goto"){String w=S("TARGET");Sp*q=find(w);if(q){me.x=q->x;me.y=q->y;}else if(w.indexOf("random")>=0){me.x=random(-220,221);me.y=random(-160,161);}}
    else if(o=="motion_setx")me.x=N("PX"); else if(o=="motion_sety")me.y=N("PY");
    else if(o=="motion_changexby")me.x+=N("DX"); else if(o=="motion_changeyby")me.y+=N("DY");
    else if(o=="motion_turnright")me.dir+=N("DEGREES"); else if(o=="motion_turnleft")me.dir-=N("DEGREES");
    else if(o=="motion_pointindirection")me.dir=N("DIRECTION");
    else if(o=="motion_ifonedgebounce"){double r=24*me.size/100,dx=sin(me.dir*PI/180),dy=cos(me.dir*PI/180);
      if(fabs(me.x)+r>=240){dx=me.x>0?-fabs(dx):fabs(dx);me.x=constrain(me.x,r-240,240-r);}
      if(fabs(me.y)+r>=180){dy=me.y>0?-fabs(dy):fabs(dy);me.y=constrain(me.y,r-180,180-r);}
      me.dir=atan2(dx,dy)*180/PI;}
    else if(o=="looks_show")me.vis=true; else if(o=="looks_hide")me.vis=false;
    else if(o=="looks_setsizeto")me.size=max(1.0,N("SIZE")); else if(o=="looks_changesizeby")me.size=max(1.0,me.size+N("CHANGE"));
    else if(o=="looks_switchcostumeto")pickLook(me.cos,me.g["costumes"],in(b,"COSTUME",t));
    else if(o=="looks_nextcostume")pickLook(me.cos,me.g["costumes"],V("next"));
    else if(o=="looks_switchbackdropto"){for(auto&q:sp)if(q.stage)pickLook(q.bd,q.g["backdrops"],in(b,"BACKDROP",t));}
    else if(o=="looks_nextbackdrop"){for(auto&q:sp)if(q.stage)pickLook(q.bd,q.g["backdrops"],V("next"));}
    else if(o=="sensing_askandwait"){String q=S("QUESTION");typed="";asking=true;dirty=true;
      while(asking){L.fillRect(0,L.height()-24,L.width(),24,0xFFFF);L.setTextColor(0);L.setCursor(2,L.height()-22);L.print(q);L.setCursor(2,L.height()-10);L.print(typed);dirty=true;
        if(!nap(t,30)){asking=false;return false;}}
      answer=typed;L.fillRect(0,L.height()-24,L.width(),24,KEYCOL);dirty=true;}
    else if(o=="cardputer_led")neopixelWrite(21,constrain((int)N("R"),0,255),constrain((int)N("G"),0,255),constrain((int)N("B"),0,255));
    else if(o=="cardputer_play_file"){stopFile();String f=path(S("PATH")),low=f;low.toLowerCase();
      if(sd()&&SD.exists(f)){src=new AudioFileSourceSD(f.c_str());gen=low.endsWith(".wav")?(AudioGenerator*)new AudioGeneratorWAV():new AudioGeneratorMP3();if(!gen->begin(src,&out))stopFile();}}
    else if(o=="cardputer_stop_file")stopFile();
    else if(o=="looks_say"||o=="looks_think"){me.say=S("MESSAGE");dirty=true;}
    else if(o=="looks_sayforsecs"||o=="looks_thinkforsecs"){me.say=S("MESSAGE");dirty=true;if(!nap(t,max(0.0,N("SECS"))*1000))return false;me.say="";dirty=true;}
    else if(!osMode&&(o=="sound_play"||o=="sound_playuntildone")&&playClip(S("SOUND"))){
      if(o=="sound_playuntildone")while(M5Cardputer.Speaker.isPlaying(0))if(!nap(t,20))return false;}
    else if((o=="sound_play"||o=="sound_playuntildone")&&(isExt(S("SOUND"),".mp3")||isExt(S("SOUND"),".wav"))){
      stopFile();String f=path(S("SOUND"));if(sd()&&SD.exists(f)){src=new AudioFileSourceSD(f.c_str());gen=isExt(f,".wav")?(AudioGenerator*)new AudioGeneratorWAV():new AudioGeneratorMP3();if(!gen->begin(src,&out))stopFile();}
      if(o=="sound_playuntildone")while(gen)if(!nap(t,20))return false;}
    else if(o=="sound_play"||o=="sound_playuntildone"){int ms=sfx(S("SOUND"));if(o=="sound_playuntildone"&&!nap(t,ms))return false;}
    else if(o=="sound_stopallsounds"){notes.clear();stopFile();M5Cardputer.Speaker.stop();}
    else if(o=="sound_setvolumeto"||o=="sound_changevolumeby"){volume=constrain((int)(o=="sound_setvolumeto"?N("PERCENT"):volume+N("CHANGE")),0,100);M5Cardputer.Speaker.setVolume(volume*255/100);}
    else if(o=="cardputer_show_picture"){String f=path(S("PATH")),low=f;low.toLowerCase();int x=N("X"),y=N("Y");
      if(sd()){if(low.endsWith(".png"))L.drawPngFile(SD,f.c_str(),x,y);else if(low.endsWith(".bmp"))L.drawBmpFile(SD,f.c_str(),x,y);else L.drawJpgFile(SD,f.c_str(),x,y);}}
    else if(o=="cardputer_sd_delete"){if(sd())SD.remove(path(S("PATH")));}
    else if(o=="cardputer_wifi_connect"){WiFi.mode(WIFI_STA);WiFi.begin(S("SSID").c_str(),S("PASS").c_str());for(int i=0;i<200&&WiFi.status()!=WL_CONNECTED;i++)if(!nap(t,50))return false;}
    else if(o=="cardputer_http_get"){HTTPClient h;String u=S("URL");httpCode=0;httpBody="";if(h.begin(u)){httpCode=h.GET();if(httpCode>0)httpBody=h.getString().substring(0,500);h.end();}}
    else if(o=="cardputer_screen_rotation")rotate(lround(N("ROT")/90.0));
    else if(o=="cardputer_sd_write"||o=="cardputer_sd_append"){if(sd()){File f=SD.open(path(S("PATH")),o=="cardputer_sd_append"?FILE_APPEND:FILE_WRITE);if(f){f.print(S("TEXT"));f.close();}}}
  }
  return !t->kill;
}
void task(void*p){Th*t=(Th*)p;xSemaphoreTake(mx,portMAX_DELAY);run(t->body,t);t->live=false;xSemaphoreGive(mx);vTaskDelete(NULL);}
void start(Th*t){if(t->live)return;t->live=true;t->kill=false;if(xTaskCreate(task,"s",12288,t,1,NULL)!=pdPASS)t->live=false;}
void startHats(const char*type,const char*field,const String&val,std::vector<Th*>*out){
  String v=val;v.toLowerCase();
  for(auto t:th){if(strcmp(t->hat["type"]|"",type))continue;
    if(field){String f=fld(t->hat,field);f.toLowerCase();if(f!=v&&!(f=="any"&&!strcmp(field,"KEY")))continue;}
    start(t);if(out)out->push_back(t);}
}
// ---- Craft OS: used when no program is baked into the firmware ----
WebServer web(80); File up; Preferences pref; String got;
bool isExt(String n,const char*e){n.toLowerCase();return n.endsWith(e);}
// ; . , / work as arrows without holding fn
char key(){M5Cardputer.update();if(!M5Cardputer.Keyboard.isChange()||!M5Cardputer.Keyboard.isPressed())return 0;
 auto st=M5Cardputer.Keyboard.keysState();if(st.enter)return '\n';if(st.del)return '\b';if(st.word.size())return st.word[0];return st.space?' ':0;}
void page(const String&title){auto&D=M5Cardputer.Display;D.fillScreen(0);D.setTextSize(1);D.fillRect(0,0,240,17,D.color565(255,130,30));D.setTextColor(0);D.setCursor(5,5);D.print(title);
 if(WiFi.status()==WL_CONNECTED){D.setCursor(176,5);D.print("WiFi");}
 int bat=M5Cardputer.Power.getBatteryLevel();if(bat>=0){D.setCursor(208,5);D.print(String(bat)+"%");}D.setTextColor(0xFFFF);}
void say(const String&title,const String&a,const String&b=""){page(title);auto&D=M5Cardputer.Display;D.setCursor(6,40);D.print(a);D.setCursor(6,58);D.print(b);}
void waitKey(){while(!key())delay(10);}
bool receive(){
 if(!Serial.available())return false;String h=Serial.readStringUntil('\n');if(!h.startsWith("CCPUT "))return false;
 int sp=h.indexOf(' ',6);long size=h.substring(6,sp).toInt();String name=h.substring(sp+1);name.trim();
 if(sp<0||size<=0||name.indexOf('/')>=0||!sd()){Serial.println("ERR no SD card");return false;}
 SD.mkdir("/CraftOS");File f=SD.open("/CraftOS/.part",FILE_WRITE);if(!f){Serial.println("ERR cannot write");return false;}
 say("Receiving",name);Serial.println("OK");static uint8_t buf[512];long got=0;
 while(got<size){size_t want=min(512L,size-got),n=Serial.readBytes(buf,want);if(n!=want||f.write(buf,n)!=n)break;got+=n;Serial.println(".");}
 f.close();if(got==size){SD.remove("/CraftOS/"+name);SD.rename("/CraftOS/.part","/CraftOS/"+name);Serial.println("DONE");}else{SD.remove("/CraftOS/.part");Serial.println("ERR transfer stopped");}
 return true;
}
int menu(const String&title,std::vector<String>&items,int at=0,const char*hint=";/. move  Enter open  , back"){
 auto&D=M5Cardputer.Display;bool draw=true;const uint32_t col[]={0x4C97FF,0x9966FF,0x2EAE5B,0xFFAB19,0xCF63CF,0x0FA08C};
 while(true){
  if(draw){draw=false;page(title);int n=items.size(),top=max(0,at-5);
   for(int i=top;i<n&&i<top+6;i++){int y=22+(i-top)*16;uint32_t c=col[i%6];if(i==at)D.fillRoundRect(2,y-4,231,16,4,D.color565(55,65,100));
    D.fillRoundRect(6,y-3,14,14,4,D.color565(c>>16,(c>>8)&255,c&255));D.setTextColor(0xFFFF);D.setCursor(10,y);D.print(items[i].substring(0,1));D.setCursor(26,y);D.print(items[i].substring(0,32));}
   if(n>6){D.fillRect(236,20,3,94,D.color565(40,40,60));D.fillRect(236,20+94*top/n,3,94*6/n,D.color565(255,130,30));}
   D.setTextColor(D.color565(150,150,170));D.setCursor(6,124);D.print(hint);D.setTextColor(0xFFFF);}
  if(receive())return -1;
  char k=key();int n=items.size();
  if(k==';'){at=(at+n-1)%n;draw=true;}else if(k=='.'){at=(at+1)%n;draw=true;}
  else if(k=='\n'||k=='/')return at;else if(k==','||k=='`')return -1;else if(k=='\b')return -100-at;
  delay(10);
 }
}
bool typeText(const String&title,String&v){
 v="";while(true){say(title,v+"_","Enter = OK   ` = cancel");char k=0;while(!(k=key()))delay(10);
  if(k=='\n')return true;if(k=='`')return false;if(k=='\b'){if(v.length())v.remove(v.length()-1);}else if(v.length()<63)v+=k;}
}
void connectSaved(){String s=pref.getString("ssid","");if(s.length()){WiFi.mode(WIFI_STA);WiFi.begin(s.c_str(),pref.getString("pass","").c_str());}}
void wifiSetup(){
 say("Wi-Fi","Looking for networks...");WiFi.mode(WIFI_STA);WiFi.disconnect();int n=WiFi.scanNetworks();
 std::vector<String> l;for(int i=0;i<n;i++)l.push_back(WiFi.SSID(i));
 if(l.empty()){say("Wi-Fi","No networks found.","Press a key.");waitKey();return;}
 int i=menu("Choose Wi-Fi",l);if(i<0){connectSaved();return;}
 String pw;if(!typeText("Password",pw)){connectSaved();return;}
 say("Wi-Fi","Connecting...");WiFi.begin(l[i].c_str(),pw.c_str());
 for(int t=0;t<150&&WiFi.status()!=WL_CONNECTED;t++)delay(100);
 if(WiFi.status()==WL_CONNECTED){pref.putString("ssid",l[i]);pref.putString("pass",pw);say("Wi-Fi","Connected: "+WiFi.localIP().toString(),"Press a key.");}
 else say("Wi-Fi","Could not connect.","Check the password.");
 waitKey();
}
void upload(bool hotspot){
 static bool routes=false;
 if(!sd()){say("Upload","Insert an SD card.","Press a key.");waitKey();return;}
 if(!hotspot&&WiFi.status()!=WL_CONNECTED){say("Upload","Connect to Wi-Fi first.","Press a key.");waitKey();return;}
 if(hotspot){WiFi.mode(WIFI_AP);WiFi.softAP("CraftOS","craftos123");}
 if(!routes){routes=true;
  web.on("/",[](){String h="<meta charset=utf-8><meta name=viewport content='width=device-width'><style>body{font:16px sans-serif;background:#161a26;color:#fff;max-width:520px;margin:auto;padding:14px}h2{color:#ff821e}div{background:#252b3d;border-radius:12px;padding:12px;margin:8px 0}input{font:inherit;border-radius:8px;border:0;padding:7px;max-width:100%}button{font:inherit;border:0;border-radius:8px;padding:7px 12px;background:#ff821e;margin:4px 4px 0 0}.x{background:#e0454b;color:#fff}</style><h2>Craft OS</h2><div><form method=post action=/up enctype=multipart/form-data><input type=file name=f accept='.ccsp,.mp3,.wav'><button>Upload</button></form></div>";
    File dir=SD.open("/CraftOS");for(File f=dir.openNextFile();f;f=dir.openNextFile()){String n=f.name();n.replace("&","&amp;");n.replace("'","&#39;");n.replace("<","&lt;");
      h+="<div><form method=post action=/ren><input type=hidden name=n value='"+n+"'><input name=to value='"+n+"'><button>Rename</button><button class=x formaction=/del onclick=\"return confirm('Delete?')\">Delete</button></form></div>";}
    web.send(200,"text/html",h);});
  web.on("/ren",HTTP_POST,[](){String n=web.arg("n"),to=web.arg("to");if(to.length()&&n.indexOf('/')<0&&to.indexOf('/')<0&&!SD.exists("/CraftOS/"+to))SD.rename("/CraftOS/"+n,"/CraftOS/"+to);web.sendHeader("Location","/");web.send(303);});
  web.on("/del",HTTP_POST,[](){String n=web.arg("n");if(n.indexOf('/')<0)SD.remove("/CraftOS/"+n);web.sendHeader("Location","/");web.send(303);});
  web.on("/up",HTTP_POST,[](){web.sendHeader("Location","/");web.send(303);},[](){HTTPUpload&u=web.upload();
   if(u.status==UPLOAD_FILE_START){SD.mkdir("/CraftOS");up=SD.open("/CraftOS/"+u.filename,FILE_WRITE);}
   else if(u.status==UPLOAD_FILE_WRITE&&up)up.write(u.buf,u.currentSize);
   else if(up){got=up.name();up.close();}});
 }
 web.begin();got="-";String shown="";
 while(true){
  if(got!=shown){shown=got;String a="Open "+(hotspot?WiFi.softAPIP():WiFi.localIP()).toString();
   say("Upload",a,hotspot?"Join Wi-Fi CraftOS / craftos123":"Use a device on the same Wi-Fi");
   auto&D=M5Cardputer.Display;D.setCursor(6,82);if(got!="-")D.print("Received "+got);D.setCursor(6,124);D.print(", = back");}
  web.handleClient();char k=key();if(k==','||k=='`')break;delay(2);
 }
 web.stop();if(hotspot){WiFi.softAPdisconnect(true);connectSaved();}
}
void settings(){
 int at=0;while(true){
  int vol=pref.getInt("vol",50),bri=pref.getInt("bri",80);
  std::vector<String> l={"Wi-Fi network","Upload over my Wi-Fi","Upload with hotspot","Volume: "+String(vol),"Brightness: "+String(bri),"About"};
  at=menu("Settings",l,at);if(at<0)return;
  if(at==0)wifiSetup();else if(at==1)upload(false);else if(at==2)upload(true);
  else if(at==3){vol=vol>=100?0:vol+25;pref.putInt("vol",vol);M5Cardputer.Speaker.setVolume(vol*255/100);M5Cardputer.Speaker.tone(880,80);}
  else if(at==4){bri=bri>=100?20:bri+20;pref.putInt("bri",bri);M5Cardputer.Display.setBrightness(bri*255/100);}
  else{say("About","Craft OS","Apps: /CraftOS/*.ccsp");waitKey();}
 }
}
void osMenu(){
 pref.begin("craftos");volume=pref.getInt("vol",50);M5Cardputer.Speaker.setVolume(volume*255/100);M5Cardputer.Display.setBrightness(pref.getInt("bri",80)*255/100);connectSaved();
 {auto&D=M5Cardputer.Display;D.fillScreen(0);D.fillRoundRect(84,24,72,56,12,D.color565(255,130,30));D.setTextSize(4);D.setTextColor(0);D.setCursor(98,37);D.print("CO");D.setTextSize(2);D.setTextColor(0xFFFF);D.setCursor(72,96);D.print("Craft OS");D.setTextSize(1);delay(900);}
 int at=pref.getInt("last",0);
 while(true){
  std::vector<String> files,l;
  if(sd()){SD.mkdir("/CraftOS");File dir=SD.open("/CraftOS");for(File f=dir.openNextFile();f;f=dir.openNextFile()){String n=f.name();if(isExt(n,".ccsp"))files.push_back(n);}}
  for(auto&n:files)l.push_back(n.substring(0,n.length()-5));
  l.push_back("Settings");
  if(at>=(int)l.size())at=0;
  int i=menu(sdOk?"Craft OS":"Craft OS - no SD card",l,at,"Enter open   del = delete app");
  if(i<=-100){int d=-100-i;at=d;if(d<(int)files.size()){say("Delete "+l[d].substring(0,18)+"?","Enter = delete","Any other key = keep");char k=0;while(!(k=key()))delay(10);if(k=='\n')SD.remove("/CraftOS/"+files[d]);}continue;}
  if(i<0)continue;at=i;
  if(i==(int)files.size()){settings();continue;}
  pref.putInt("last",i);
  File in=SD.open("/CraftOS/"+files[i]);JsonDocument filter;filter["run"]=true;
  auto err=deserializeJson(doc,in,DeserializationOption::Filter(filter),DeserializationOption::NestingLimit(100));
  usesG0=in.seek(0)&&in.find("cardputer_button");in.close();
  if(!err&&!doc["run"].isNull()){while(M5Cardputer.Keyboard.isPressed()){M5Cardputer.update();delay(10);}M5Cardputer.Display.fillScreen(0);return;}
  say("Cannot open","Save it again in Studio,","then copy it here.");waitKey();
 }
}
void setup(){
  Serial.setRxBufferSize(2048);Serial.begin(115200);Serial.setTimeout(3000);
  auto cfg=M5.config();M5Cardputer.begin(cfg,true);
  M5Cardputer.Display.setRotation(1);
  if(M5Cardputer.Display.width()<M5Cardputer.Display.height())M5Cardputer.Display.setRotation(0); // always start landscape
  base=M5Cardputer.Display.getRotation();canvas();M5Cardputer.Speaker.setVolume(128);
  mx=xSemaphoreCreateMutex();
  const char* volatile vp=PROG; const char*p=vp;
  if(p[0]!='{'){osMode=true;osMenu();}
  else if(deserializeJson(doc,p,DeserializationOption::NestingLimit(100))){M5Cardputer.Display.print("Damaged program. Build the .bin again.");return;}
  J root=osMode?J(doc["run"]):J(doc.as<JsonVariantConst>());
  for(J v:root["variables"].as<JsonArrayConst>()){J x=v["value"];vars[v["name"]|""]=x.is<const char*>()?V(x.as<const char*>()):V(x.as<double>());}
  mons.clear();int row=0;
  for(J v:root["variables"].as<JsonArrayConst>()){String n=v["name"]|"";J p=root["mon"][String("var:")+n];mons.push_back({n,false,p["x"]|2,p["y"]|(2+row*15),!(p["off"]|false)});row++;}
  row=0;for(J v:root["lists"].as<JsonArrayConst>()){String n=v["name"]|"";for(J e:v["items"].as<JsonArrayConst>())lists[n].push_back(e.is<const char*>()?String(e.as<const char*>()):V(e.as<double>()).str());
    J p=root["mon"][String("list:")+n];mons.push_back({n,true,p["x"]|150,p["y"]|(2+row*40),!(p["off"]|false)});row++;}
  int i=0;
  for(J g:root["targets"].as<JsonArrayConst>()){for(J s:g["scripts"].as<JsonArrayConst>())if(!s["hat"].isNull()){Th*t=new Th;t->hat=s["hat"];t->body=s["body"];t->target=i;th.push_back(t);}i++;}
  i=0;for(J g:root["targets"].as<JsonArrayConst>()){Sp s;s.name=g["name"]|"";s.g=g;s.stage=g["stage"]|false;J n=g["init"];
    s.x=n["x"]|((i-1)*40.0);s.y=n["y"]|0.0;s.dir=n["dir"]|90.0;s.size=n["size"]|100.0;s.cos=n["costume"]|0;s.bd=n["backdrop"]|0;s.vis=!(g["hidden"]|false);sp.push_back(s);i++;}
  if(!osMode)usesG0=strstr(p,"cardputer_button")!=nullptr;
  t0=millis();
  xSemaphoreTake(mx,portMAX_DELAY);startHats("event_whenflagclicked",nullptr,"");xSemaphoreGive(mx);
}
void loop(){
  M5Cardputer.update();
  // G0 button: turn the screen a quarter and start the program again so it redraws
  static int quarter=0;
  if(!usesG0&&M5Cardputer.BtnA.wasPressed()){xSemaphoreTake(mx,portMAX_DELAY);quarter=(quarter+1)&3;rotate(quarter);for(auto t:th)t->kill=true;restart=true;xSemaphoreGive(mx);}
  auto st=M5Cardputer.Keyboard.keysState();
  std::vector<String> now;
  for(char c:st.word){String k(c);k.toLowerCase();if(k==" ")continue;now.push_back(k);
    if(k==";")now.push_back("up");if(k==".")now.push_back("down");if(k==",")now.push_back("left");if(k=="/")now.push_back("right");if(k=="`")now.push_back("esc");}
  if(st.space)now.push_back("space"); if(st.enter)now.push_back("enter"); if(st.del)now.push_back("backspace"); if(st.tab)now.push_back("tab");
  if(osMode&&!now.empty()&&now[0]=="`")ESP.restart(); // back to the OS menu
  xSemaphoreTake(mx,portMAX_DELAY);
  std::vector<String> old=down;down=now;
  auto has=[](std::vector<String>&v,const String&k){for(auto&x:v)if(x==k)return true;return false;};
  for(auto&k:now)if(!has(old,k)){lastKey=k;if(asking&&k=="enter"){asking=false;continue;}if(k.length()==1)typed+=k;else if(k=="space")typed+=" ";else if(k=="backspace"&&typed.length())typed.remove(typed.length()-1);startHats("event_whenkeypressed","KEY",k);}
  for(auto&k:old)if(!has(now,k))startHats("cardputer_whenkeyreleased","KEY",k);
  if(restart){bool busy=false;for(auto t:th)busy|=t->live;if(!busy){restart=false;startHats("event_whenflagclicked",nullptr,"");}}
  if(gen&&!gen->loop())stopFile();
  if(noteAt<notes.size()&&millis()>=noteEnd){Note n=notes[noteAt++];M5Cardputer.Speaker.tone(n.f,n.ms);noteEnd=millis()+n.ms;}
  static uint32_t last=0;if(dirty&&millis()-last>=33){last=millis();dirty=false;compose();frame.pushSprite(0,0);}
  bool playing=gen!=nullptr;
  xSemaphoreGive(mx);
  delay(playing?1:16);
}
