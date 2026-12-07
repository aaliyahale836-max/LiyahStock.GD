#include <iostream>
#include <iomanip>
#include <string>
#include <sstream>
#include <vector>
#include <algorithm>
#include <queue>
#include <fstream>
#include <ctime>
#include <map>
using namespace std;
struct Product { int id; string name; int cents, qty; int cost=0, expiry=0, sold=0; };
struct Node { Product p; Node* next; };
struct Sale { int id, qty; long long revenue, profit; Sale* next; };
// Read a complete line and reject invalid or out-of-range integers.
int number(string prompt,int lo,int hi){ string s; int x; char c; while(true){cout<<prompt; if(!getline(cin,s)) exit(0); istringstream in(s); if(in>>x && !(in>>c) && x>=lo && x<=hi) return x; cout<<"Invalid input.\n";} }
// Read a nonblank product name.
string nameInput(){string s; do {cout<<"Name: "; if(!getline(cin,s)) exit(0);} while(s.find_first_not_of(" \t")==string::npos); return s;}
class Shop {
 Node* head=nullptr; Sale* top=nullptr;
 queue<int> requests; long long revenue=0, profit=0;
public:
 // Release both linked structures.
 ~Shop(){while(head){auto p=head;head=head->next;delete p;} while(top){auto p=top;top=top->next;delete p;}}
 // Linear search by unique ID.
 Node* find(int id){for(Node* p=head;p;p=p->next) if(p->p.id==id)return p;return nullptr;}
 // Reject duplicate IDs, then insert at the head.
 bool add(Product p){if(find(p.id))return false;head=new Node{p,head};return true;}
 // Protect products referenced by undo history, then unlink the matching node.
 bool remove(int id){for(Sale* s=top;s;s=s->next)if(s->id==id)return false;Node** p=&head;while(*p && (*p)->p.id!=id)p=&(*p)->next;if(!*p)return false;Node* old=*p;*p=old->next;delete old;return true;}
 // Update details; protect quantity changes while sales remain undoable.
 bool update(int id,string name,int cents,int qty){Node* p=find(id);if(!p)return false;for(Sale* s=top;s;s=s->next)if(s->id==id && qty!=p->p.qty)return false;p->p.name=name;p->p.cents=cents;p->p.qty=qty;return true;}
 // Validate available stock, push sale onto stack, then reduce stock.
 bool sell(int id,int qty){Node* p=find(id);if(!p || qty<=0 || qty>p->p.qty)return false;long long r=1LL*qty*p->p.cents, g=1LL*qty*(p->p.cents-p->p.cost);top=new Sale{id,qty,r,g,top};revenue+=r;profit+=g;p->p.sold+=qty;p->p.qty-=qty;return true;}
 // Restore stock and pop the most recent sale.
 bool undo(){if(!top)return false;Node* p=find(top->id);p->p.qty+=top->qty;p->p.sold-=top->qty;revenue-=top->revenue;profit-=top->profit;Sale* old=top;top=top->next;delete old;return true;}
 // Queue a low-stock product once, preserving request order.
 bool request(int id){auto p=find(id);if(!p || p->p.qty>=5)return false;auto q=requests;while(!q.empty()){if(q.front()==id)return false;q.pop();}requests.push(id);return true;}
 // Process the oldest request, skipping deleted products.
 void restock(){while(!requests.empty()){int id=requests.front();requests.pop();auto p=find(id);if(!p)continue;int amount=max(0,20-p->p.qty);p->p.qty+=amount;cout<<"Restocked "<<p->p.name<<": "<<amount<<" units.\n";return;}cout<<"No pending requests.\n";}
 // Show session totals; undo adjusts both totals.
 void totals(){cout<<fixed<<setprecision(2)<<"Session revenue EC$"<<revenue/100.0<<" | Profit EC$"<<profit/100.0<<'\n';}
 // Save inventory snapshots; undo and queue are session-only.
 void save(){ofstream f("inventory.txt");for(auto p=head;p;p=p->next){auto a=p->p;f<<a.id<<' '<<quoted(a.name)<<' '<<a.cents<<' '<<a.qty<<' '<<a.cost<<' '<<a.expiry<<' '<<a.sold<<'\n';}cout<<(f?"Saved.\n":"Save failed.\n");}
 // Load previously saved inventory, or signal first run.
 bool load(){ifstream f("inventory.txt");if(!f)return false;Product a;while(f>>a.id>>quoted(a.name)>>a.cents>>a.qty>>a.cost>>a.expiry>>a.sold)add(a);return true;}
 // Copy matching records into a report array, leaving inventory intact.
 vector<Product> report(int limit=1000001){vector<Product> a;for(Node* p=head;p;p=p->next)if(p->p.qty<limit)a.push_back(p->p);return a;}
};
// Compare by chosen field, using ID to break ties.
bool lessProduct(const Product& a,const Product& b,bool price){int x=price?a.cents:a.qty,y=price?b.cents:b.qty;return x==y?a.id<b.id:x<y;}
// Optimized bubble sort: swap adjacent inversions and stop on a clean pass.
void bubble(vector<Product>& a,bool price){for(size_t end=a.size();end>1;--end){bool changed=false;for(size_t j=1;j<end;++j)if(lessProduct(a[j],a[j-1],price)){swap(a[j],a[j-1]);changed=true;}if(!changed)break;}}
// Selection sort: locate the smallest remaining item and place it next.
void selection(vector<Product>& a,bool price){for(size_t i=0;i<a.size();++i){size_t m=i;for(size_t j=i+1;j<a.size();++j)if(lessProduct(a[j],a[m],price))m=j;if(m!=i)swap(a[i],a[m]);}}
// Display records with prices in Eastern Caribbean dollars.
void show(const vector<Product>& a){if(a.empty()){cout<<"No products.\n";return;}cout<<"ID | Name | EC$ | Quantity | Markup %\n";for(auto& p:a)cout<<p.id<<" | "<<p.name<<" | "<<fixed<<setprecision(2)<<p.cents/100.0<<" | "<<p.qty<<" | "<<(p.cost?to_string(100.0*(p.cents-p.cost)/p.cost):"N/A")<<'\n';}
// Drive the menu and dispatch each operation.
int main(){Shop shop;if(!shop.load()){shop.add({101,"Rice",850,12,500,0});shop.add({102,"Milk",625,3,400,20261208});shop.add({103,"Bread",450,5,250,20261209});}while(true){cout<<"\nSPICESTOCK GD\n1 Add  2 View  3 Search  4 Update  5 Remove\n6 Sale  7 Undo  8 Low stock  9 Sort  10 Expiry  11 Queue restock  12 Process restock\n13 Profit  14 Best sellers  15 Save  0 Save and exit\n";int op=number("Choice: ",0,15);if(!op){shop.save();break;}if(op==15){shop.save();continue;}if(op==13){shop.totals();continue;}if(op==12){shop.restock();continue;}if(op==11){cout<<(shop.request(number("Product ID: ",1,1000000))?"Queued.\n":"Rejected.\n");continue;}if(op==10){int cutoff=number("Expiry cutoff YYYYMMDD: ",19000101,99991231);for(auto p:shop.report())if(p.expiry && p.expiry<=cutoff)cout<<p.name<<" expires "<<p.expiry<<"\n";continue;}if(op==14){auto a=shop.report();for(size_t i=a.size();i>1;--i)for(size_t j=1;j<i;++j)if(a[j].sold>a[j-1].sold)swap(a[j],a[j-1]);for(auto p:a)cout<<p.name<<": "<<p.sold<<" sold\n";continue;}bool ok=false;if(op==2){show(shop.report());continue;}if(op==7)ok=shop.undo();else if(op==8 || op==9){int limit=op==8?number("Stock below: ",0,1000001):1000001;auto a=shop.report(limit);bool price=op==9 && number("1 Price, 2 Quantity: ",1,2)==1;int method=number("1 Bubble, 2 Selection: ",1,2);if(method==1)bubble(a,price);else selection(a,price);show(a);continue;}else{int id=number("Product ID: ",1,1000000);if(op==1 || op==4){string name=nameInput();int cents=number("Price in cents: ",1,100000000);int qty=number("Quantity: ",0,1000000);if(op==1){int cost=number("Cost in cents: ",0,100000000);int expiry=number("Expiry YYYYMMDD (0 if none): ",0,99991231);ok=shop.add({id,name,cents,qty,cost,expiry});}else ok=shop.update(id,name,cents,qty);}else if(op==3){auto p=shop.find(id);if(p)show({p->p});else cout<<"Not found.\n";continue;}else if(op==5)ok=shop.remove(id);else if(op==6)ok=shop.sell(id,number("Sale quantity: ",1,1000000));}cout<<(ok?"Success.\n":"Rejected: invalid ID, stock, duplicate or protected undo history.\n");}}
