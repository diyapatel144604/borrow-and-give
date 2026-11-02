#include <algorithm>
#include <httplib.h>
#include <nlohmann/json.hpp>
#include <sqlite3.h>
#include "data_structures.hpp"
#include <cstdlib>
#include <iostream>
#include <mutex>
#include <string>
#include <vector>
using json=nlohmann::json;
static sqlite3* db=nullptr;
static std::mutex dbMutex;
static LinkedList<std::string> studentIndex,itemIndex;
static ItemHashTable itemHash;
static LinkedQueue<std::string> pendingRequests;
static ArrayStack<std::string,100> undoStack;
static PriceBST paidPriceTree;
static std::string currentStudent(){const char*p=std::getenv("BG_DEMO_STUDENT_ID");return p?p:"S001";}
static void sql(const char*s){char*e=nullptr;if(sqlite3_exec(db,s,nullptr,nullptr,&e)!=SQLITE_OK){std::string m=e?e:"SQLite error";sqlite3_free(e);throw std::runtime_error(m);}}
static std::string text(sqlite3_stmt*s,int c){const unsigned char*p=sqlite3_column_text(s,c);return p?(const char*)p:"";}
static void reply(httplib::Response&r,const json&j,int status=200){r.status=status;r.set_content(j.dump(),"application/json");}
static void cors(httplib::Response&r){r.set_header("Access-Control-Allow-Origin","*");r.set_header("Access-Control-Allow-Methods","GET, POST, PATCH, OPTIONS");r.set_header("Access-Control-Allow-Headers","Content-Type, Authorization");}
static json item(sqlite3_stmt*s){
 return {{"id",text(s,0)},{"title",text(s,1)},{"description",text(s,2)},{"category",text(s,3)},{"condition",text(s,4)},
 {"sharingType",text(s,5)},{"pricePerDay",sqlite3_column_double(s,6)},{"availability",text(s,7)},{"image",text(s,8)},
 {"ownerId",text(s,9)},{"ownerName",text(s,10)},{"college",text(s,11)},{"postedAt",text(s,12)}};
}
static json student(){
 sqlite3_stmt*s=nullptr;sqlite3_prepare_v2(db,"SELECT id,name,college,email,rating,items_shared FROM students WHERE id=?",-1,&s,nullptr);
 auto id=currentStudent();sqlite3_bind_text(s,1,id.c_str(),-1,SQLITE_TRANSIENT);
 json j=nullptr;if(sqlite3_step(s)==SQLITE_ROW){std::string name=text(s,1),initials;for(char c:name)if(c>='A'&&c<='Z')initials+=c;
 j={{"id",text(s,0)},{"name",name},{"college",text(s,2)},{"email",text(s,3)},{"avatarInitials",initials},{"joined","Nov 2026"},{"rating",sqlite3_column_double(s,4)},{"itemsShared",sqlite3_column_int(s,5)}};}
 sqlite3_finalize(s);return j;
}
static std::string id(const char*p){static int n=100;return std::string(p)+std::to_string(++n);}
static void init(){
 if(sqlite3_open("borrow_give.db",&db)!=SQLITE_OK)throw std::runtime_error("Cannot open database");
 sql("PRAGMA foreign_keys=ON;"
 "CREATE TABLE IF NOT EXISTS students(id TEXT PRIMARY KEY,name TEXT NOT NULL,college TEXT NOT NULL,email TEXT NOT NULL UNIQUE,rating REAL DEFAULT 5,items_shared INTEGER DEFAULT 0);"
 "CREATE TABLE IF NOT EXISTS items(id TEXT PRIMARY KEY,owner_id TEXT NOT NULL REFERENCES students(id),title TEXT NOT NULL,description TEXT,category TEXT,condition TEXT,sharing_type TEXT,price_per_day REAL DEFAULT 0,availability TEXT,image TEXT,posted_at TEXT,status TEXT DEFAULT 'available');"
 "CREATE TABLE IF NOT EXISTS requests(id TEXT PRIMARY KEY,item_id TEXT REFERENCES items(id),requester_id TEXT REFERENCES students(id),owner_id TEXT REFERENCES students(id),message TEXT,duration_days INTEGER,status TEXT,created_at TEXT);"
 "CREATE TABLE IF NOT EXISTS transactions(id TEXT PRIMARY KEY,item_id TEXT REFERENCES items(id),owner_id TEXT,borrower_id TEXT,type TEXT,amount REAL,date TEXT,due_date TEXT,status TEXT);");
 sql("INSERT OR IGNORE INTO students(id,name,college,email) VALUES('S001','Demo Student','GTU','student@gtu.example');"
 "INSERT OR IGNORE INTO students(id,name,college,email) VALUES('S002','Aarav Patel','GTU','aarav@gtu.example');"
 "INSERT OR IGNORE INTO students(id,name,college,email) VALUES('S003','Mira Shah','GTU','mira@gtu.example');"
 "INSERT OR IGNORE INTO items(id,owner_id,title,description,category,condition,sharing_type,price_per_day,availability,image,posted_at) VALUES"
 "('I001','S002','Engineering Textbook Bundle','First-year engineering reference books.','Books','Good','free',0,'Available this semester','','Nov 2, 2026'),"
 "('I002','S003','Scientific Calculator','Calculator with protective case.','Electronics','Like New','paid',25,'Weekdays, up to 5 days','','Nov 2, 2026'),"
 "('I003','S001','Old Calculus Textbook','Giving this book permanently.','Books','Fair','giveaway',0,'Pickup by arrangement','','Nov 2, 2026');");
}
int main(){
 try{
 init();httplib::Server server;
 server.set_pre_routing_handler([](const httplib::Request&,httplib::Response&r){cors(r);return httplib::Server::HandlerResponse::Unhandled;});
 server.Options(R"(.*)",[](const httplib::Request&,httplib::Response&r){cors(r);r.status=204;});
 server.Get("/api/health",[](const auto&,auto&r){reply(r,{{"ok",true},{"service","Borrow & Give C++ API"}});});
 server.Get("/api/colleges",[](const auto&,auto&r){reply(r,json::array({"GTU","IIT Delhi","Delhi University","BITS Pilani","NIT Trichy","Jadavpur University","Christ University"}));});
 server.Get("/api/me",[](const auto&,auto&r){auto j=student();if(j.is_null())reply(r,{{"error","Demo profile not found"}},404);else reply(r,j);});
 server.Get("/api/items",[](const httplib::Request&q,httplib::Response&r){
  std::string query="SELECT i.id,i.title,i.description,i.category,i.condition,i.sharing_type,i.price_per_day,i.availability,i.image,i.owner_id,s.name,s.college,i.posted_at FROM items i JOIN students s ON s.id=i.owner_id WHERE i.status='available'";
  std::vector<std::string>a;
  if(q.has_param("q")){query+=" AND (lower(i.title) LIKE ? OR lower(i.description) LIKE ?)";auto v="%"+q.get_param_value("q")+"%";a.push_back(v);a.push_back(v);}
  if(q.has_param("category")){query+=" AND i.category=?";a.push_back(q.get_param_value("category"));}
  if(q.has_param("college")){query+=" AND s.college=?";a.push_back(q.get_param_value("college"));}
  if(q.has_param("type")){query+=" AND i.sharing_type=?";a.push_back(q.get_param_value("type"));}
  query+=" ORDER BY i.posted_at DESC";sqlite3_stmt*s=nullptr;sqlite3_prepare_v2(db,query.c_str(),-1,&s,nullptr);
  for(size_t i=0;i<a.size();++i)sqlite3_bind_text(s,(int)i+1,a[i].c_str(),-1,SQLITE_TRANSIENT);
  json out=json::array();while(sqlite3_step(s)==SQLITE_ROW)out.push_back(item(s));sqlite3_finalize(s);reply(r,out);
 });
 server.Get(R"(/api/items/([^/]+))",[](const httplib::Request&q,httplib::Response&r){
  sqlite3_stmt*s=nullptr;sqlite3_prepare_v2(db,"SELECT i.id,i.title,i.description,i.category,i.condition,i.sharing_type,i.price_per_day,i.availability,i.image,i.owner_id,st.name,st.college,i.posted_at FROM items i JOIN students st ON st.id=i.owner_id WHERE i.id=?",-1,&s,nullptr);
  auto key=q.matches[1].str();sqlite3_bind_text(s,1,key.c_str(),-1,SQLITE_TRANSIENT);if(sqlite3_step(s)==SQLITE_ROW)reply(r,item(s));else reply(r,{{"error","Item not found"}},404);sqlite3_finalize(s);
 });
 server.Post("/api/items",[](const httplib::Request&q,httplib::Response&r){
  try{auto j=json::parse(q.body);auto typ=j.value("sharingType","free");double price=j.value("pricePerDay",0.0);
   if(typ!="free"&&typ!="paid"&&typ!="giveaway")throw std::runtime_error("Invalid sharingType");
   if(typ=="paid"&&price<=0)throw std::runtime_error("Paid items need a positive pricePerDay");
   auto newId=id("I"),owner=currentStudent();sqlite3_stmt*s=nullptr;
   const char*query="INSERT INTO items(id,owner_id,title,description,category,condition,sharing_type,price_per_day,availability,image,posted_at) VALUES(?,?,?,?,?,?,?,?,?,?, 'Nov 2, 2026')";
   sqlite3_prepare_v2(db,query,-1,&s,nullptr);
   std::string title=j.at("title").get<std::string>(),desc=j.value("description",""),cat=j.value("category","Others"),cond=j.value("condition","Good"),avail=j.value("availability","Available"),img=j.value("image","");
   const std::string vals[]={newId,owner,title,desc,cat,cond,typ,avail,img};
   for(int k=0;k<6;k++)sqlite3_bind_text(s,k+1,vals[k].c_str(),-1,SQLITE_TRANSIENT);
   sqlite3_bind_double(s,8,price);sqlite3_bind_text(s,9,vals[7].c_str(),-1,SQLITE_TRANSIENT);sqlite3_bind_text(s,10,vals[8].c_str(),-1,SQLITE_TRANSIENT);
   if(sqlite3_step(s)!=SQLITE_DONE)throw std::runtime_error(sqlite3_errmsg(db));sqlite3_finalize(s);
   itemHash.insert(newId);undoStack.push(newId);reply(r,{{"id",newId}},201);
  }catch(const std::exception&e){reply(r,{{"error",e.what()}},400);}
 });
 server.Post("/api/requests",[](const httplib::Request&q,httplib::Response&r){
  try{auto j=json::parse(q.body);auto itemId=j.at("itemId").get<std::string>();sqlite3_stmt*s=nullptr;
   sqlite3_prepare_v2(db,"SELECT owner_id FROM items WHERE id=? AND status='available'",-1,&s,nullptr);sqlite3_bind_text(s,1,itemId.c_str(),-1,SQLITE_TRANSIENT);
   if(sqlite3_step(s)!=SQLITE_ROW){sqlite3_finalize(s);reply(r,{{"error","Item unavailable"}},404);return;}auto owner=text(s,0);sqlite3_finalize(s);
   auto rid=id("R"),requester=currentStudent();if(owner==requester){reply(r,{{"error","Cannot request your own item"}},400);return;}
   sqlite3_prepare_v2(db,"INSERT INTO requests(id,item_id,requester_id,owner_id,message,duration_days,status,created_at) VALUES(?,?,?,?,?,?,'pending','Today')",-1,&s,nullptr);
   auto msg=j.value("message","");int days=std::max(1,j.value("durationDays",1));
   const std::string vals[]={rid,itemId,requester,owner,msg};for(int k=0;k<5;k++)sqlite3_bind_text(s,k+1,vals[k].c_str(),-1,SQLITE_TRANSIENT);sqlite3_bind_int(s,6,days);
   if(sqlite3_step(s)!=SQLITE_DONE)throw std::runtime_error(sqlite3_errmsg(db));sqlite3_finalize(s);pendingRequests.enqueue(rid);reply(r,{{"id",rid},{"status","pending"}},201);
  }catch(const std::exception&e){reply(r,{{"error",e.what()}},400);}
 });
 server.Patch(R"(/api/requests/([^/]+))",[](const httplib::Request&q,httplib::Response&r){
  try{auto j=json::parse(q.body);auto status=j.at("status").get<std::string>();if(status!="accepted"&&status!="rejected")throw std::runtime_error("Status must be accepted or rejected");
   sqlite3_stmt*s=nullptr;sqlite3_prepare_v2(db,"UPDATE requests SET status=? WHERE id=? AND owner_id=? AND status='pending'",-1,&s,nullptr);
   auto rid=q.matches[1].str(),owner=currentStudent();sqlite3_bind_text(s,1,status.c_str(),-1,SQLITE_TRANSIENT);sqlite3_bind_text(s,2,rid.c_str(),-1,SQLITE_TRANSIENT);sqlite3_bind_text(s,3,owner.c_str(),-1,SQLITE_TRANSIENT);
   sqlite3_step(s);int n=sqlite3_changes(db);sqlite3_finalize(s);if(!n)reply(r,{{"error","Request not found or not yours"}},404);else reply(r,{{"id",rid},{"status",status}});
  }catch(const std::exception&e){reply(r,{{"error",e.what()}},400);}
 });
 server.Get("/api/me/requests",[](const auto&,auto&r){reply(r,json::array());});
 server.Get("/api/me/transactions",[](const auto&,auto&r){reply(r,json::array());});
 server.Get("/api/me/dashboard",[](const auto&,auto&r){auto s=student();if(s.is_null()){reply(r,{{"error","No profile"}},404);return;}reply(r,{{"student",s},{"stats",{{"listed",0},{"borrowed",0},{"pendingRequests",0},{"moneySaved",0}}},{"myItems",json::array()},{"activeRequests",json::array()},{"currentlyBorrowed",json::array()},{"recentTransactions",json::array()}});});
 std::cout<<"Borrow & Give API listening on http://localhost:8080\\n";
 if(!server.listen("0.0.0.0",8080))throw std::runtime_error("Port 8080 unavailable");
 }catch(const std::exception&e){std::cerr<<"Startup error: "<<e.what()<<"\\n";return 1;}
 if(db)sqlite3_close(db);return 0;
}
