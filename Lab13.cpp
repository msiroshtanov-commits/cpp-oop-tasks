// Практичне заняття №13. Сіроштанов Максим Володимирович, ІК-52.
// Native C++17, Win32 API, COM/ADO, Microsoft Jet 4.0 (x86).
#define UNICODE
#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <oleauto.h>
#include <objidl.h>
#include <gdiplus.h>
#include <string>
#include <vector>
#include <stdexcept>
#include <algorithm>
#include <cwchar>
#include <cmath>
#include <cerrno>
#include <cstring>
#include <utility>
using std::wstring; using std::vector;

// RAII: автоматичне звільнення VARIANT і COM-посилань.
struct V {
    VARIANT v;
    V(){VariantInit(&v);}
    explicit V(long n):V(){v.vt=VT_I4;v.lVal=n;}
    explicit V(double n):V(){v.vt=VT_R8;v.dblVal=n;}
    explicit V(const wstring& s):V(){v.vt=VT_BSTR;v.bstrVal=SysAllocStringLen(s.data(),(UINT)s.size());}
    V(const V& x):V(){VariantCopy(&v,const_cast<VARIANT*>(&x.v));}
    V(V&& x) noexcept:v(x.v){VariantInit(&x.v);}
    V& operator=(V x){std::swap(v,x.v);return *this;}
    ~V(){VariantClear(&v);}
    static V null(){V a;a.v.vt=VT_NULL;return a;}
    static V missing(){V a;a.v.vt=VT_ERROR;a.v.scode=DISP_E_PARAMNOTFOUND;return a;}
    static V boolean(bool b){V a;a.v.vt=VT_BOOL;a.v.boolVal=b?VARIANT_TRUE:VARIANT_FALSE;return a;}
    static V date(DATE d){V a;a.v.vt=VT_DATE;a.v.date=d;return a;}
    bool empty()const{return v.vt==VT_NULL || v.vt==VT_EMPTY;}
    wstring str()const{if(empty())return L"";V a;if(FAILED(VariantChangeType(&a.v,const_cast<VARIANT*>(&v),0,VT_BSTR)))return L"";return wstring(a.v.bstrVal,SysStringLen(a.v.bstrVal));}
    long integer()const{V a;if(FAILED(VariantChangeType(&a.v,const_cast<VARIANT*>(&v),0,VT_I4)))throw wstring(L"Некоректне ціле число");return a.v.lVal;}
    bool truth()const{if(empty())return false;V a;return SUCCEEDED(VariantChangeType(&a.v,const_cast<VARIANT*>(&v),0,VT_BOOL))&&a.v.boolVal!=VARIANT_FALSE;}
};
void check(HRESULT hr,const wstring& context){if(FAILED(hr)){wchar_t b[32];swprintf(b,32,L"0x%08lX",(unsigned long)hr);throw context+L" ("+b+L")";}}
class Dispatch {
    V obj;
public:
    explicit Dispatch(V a):obj(std::move(a)){if(obj.v.vt!=VT_DISPATCH||!obj.v.pdispVal)throw wstring(L"ADO: об'єкт недоступний");}
    explicit Dispatch(const wchar_t* prog){CLSID cls;check(CLSIDFromProgID(prog,&cls),prog);IDispatch* d=nullptr;check(CoCreateInstance(cls,nullptr,CLSCTX_INPROC_SERVER,IID_IDispatch,(void**)&d),prog);obj.v.vt=VT_DISPATCH;obj.v.pdispVal=d;}
    V value()const{return obj;}
    V invoke(const wchar_t* name,WORD flags,vector<V> args={})const{
        LPOLESTR n=const_cast<LPOLESTR>(name);DISPID id;
        auto d=obj.v.pdispVal;check(d->GetIDsOfNames(IID_NULL,&n,1,LOCALE_USER_DEFAULT,&id),name);
        vector<VARIANTARG> reversed; for(auto i=args.rbegin();i!=args.rend();++i)reversed.push_back(i->v);
        DISPID put=DISPID_PROPERTYPUT;DISPPARAMS p{};p.rgvarg=reversed.data();p.cArgs=(UINT)reversed.size();if(flags&DISPATCH_PROPERTYPUT){p.rgdispidNamedArgs=&put;p.cNamedArgs=1;}
        EXCEPINFO ex{};UINT bad=0;V result;HRESULT hr=d->Invoke(id,IID_NULL,LOCALE_USER_DEFAULT,flags,&p,&result.v,&ex,&bad);
        if(ex.pfnDeferredFillIn)ex.pfnDeferredFillIn(&ex);
        wstring reason=ex.bstrDescription?ex.bstrDescription:L"";SysFreeString(ex.bstrSource);SysFreeString(ex.bstrDescription);SysFreeString(ex.bstrHelpFile);
        if(FAILED(hr)&&!reason.empty())throw wstring(name)+L": "+reason;check(hr,name);return result;
    }
    V get(const wchar_t* name,vector<V> args={})const{return invoke(name,DISPATCH_PROPERTYGET,std::move(args));}
    V call(const wchar_t* name,vector<V> args={})const{return invoke(name,DISPATCH_METHOD,std::move(args));}
    void put(const wchar_t* name,V a)const{invoke(name,DISPATCH_PROPERTYPUT,{a});}
};
struct Field {wstring name,label,kind,source,key,display;int limit=0;HWND edit=nullptr;vector<std::pair<long,wstring>> options;};
Field f(wstring n,wstring l,wstring k=L"text",int lim=0){Field x;x.name=n;x.label=l;x.kind=k;x.limit=lim;return x;}
Field lookup(wstring n,wstring l,wstring s,wstring key,wstring display){Field x=f(n,l,L"lookup");x.source=s;x.key=key;x.display=display;return x;}
struct Page {wstring label,table,key;bool automatic;vector<Field> fields;};
vector<Page> pages={
 {L"Студенти",L"Студенти",L"Код",true,{f(L"Прізвище",L"Прізвище",L"text",50),f(L"Ім'я",L"Ім'я",L"text",50),f(L"По батькові",L"По батькові",L"text",50),f(L"Дата народження",L"Дата народження",L"date"),f(L"Група",L"Група",L"text",20),f(L"Фотографія",L"Фотографія",L"photo")}},
 {L"Категорії",L"Категорії",L"Код",true,{f(L"Назва",L"Назва",L"text",50),f(L"Опис",L"Опис",L"memo")}},
 {L"3D-об'єкти",L"3D-об'єкти",L"Код",true,{f(L"Назва",L"Назва",L"text",100),lookup(L"Категорія",L"Категорія",L"Категорії",L"Код",L"Назва"),f(L"Формат",L"Формат",L"text",15),f(L"Опис",L"Опис",L"memo")}},
 {L"AR-сценарії",L"AR-сценарії",L"Код",true,{f(L"Назва",L"Назва",L"text",100),lookup(L"Об'єкт",L"Об'єкт",L"3D-об'єкти",L"Код",L"Назва"),f(L"Дата",L"Дата",L"date"),f(L"Активний",L"Активний",L"bool"),f(L"Опис",L"Опис",L"memo")}},
 {L"Касети",L"Касети",L"Код_кассеты",false,{f(L"Код_кассеты",L"Код касети",L"int"),f(L"Наим_кассеты",L"Назва касети",L"text",25),f(L"Тип_кассеты",L"Тип касети",L"text",35),f(L"Цена",L"Ціна",L"double"),f(L"Инф_кассете",L"Інформація про касету",L"memo")}},
 {L"Клієнти",L"Клієнт",L"Код_клиента",false,{f(L"Код_клиента",L"Код клієнта",L"int"),f(L"ФИО",L"ПІБ",L"text",30),f(L"Инф_клиенте",L"Інформація про клієнта",L"memo")}},
 {L"Пункт прокату",L"Пункт прокату",L"Код_опер",true,{lookup(L"Код_кассеты",L"Касета",L"Касети",L"Код_кассеты",L"Наим_кассеты"),f(L"Дата_Выдачи",L"Дата видачі",L"date"),f(L"Дата_Приема",L"Дата приймання",L"date"),lookup(L"Код_Клиента",L"Клієнт",L"Клієнт",L"Код_клиента",L"ФИО"),f(L"Кол_Копий",L"Кількість копій",L"int"),f(L"Дата_Возврата",L"Дата повернення",L"date"),f(L"Отметка_возврата",L"Позначка повернення",L"bool")}}
};
wstring q(const wstring& s){return L"["+s+L"]";}
class Database {
    Dispatch conn;
    Dispatch open(const wstring& sql,bool write=false){Dispatch rs(L"ADODB.Recordset");rs.call(L"Open",{V(sql),conn.value(),V(write?1L:0L),V(write?3L:1L),V(1L)});return rs;}
    Dispatch field(const Dispatch& rs,const wstring& name){Dispatch fields(rs.get(L"Fields"));return Dispatch(fields.get(L"Item",{V(name)}));}
public:
    explicit Database(const wstring& path):conn(L"ADODB.Connection"){conn.call(L"Open",{V(L"Provider=Microsoft.Jet.OLEDB.4.0;Data Source="+path+L";"),V(wstring(L"")),V(wstring(L"")),V(-1L)});}
    vector<vector<V>> read(const wstring& sql,const vector<wstring>& names){auto rs=open(sql);vector<vector<V>> result;while(!rs.get(L"EOF").truth()){vector<V> r;for(auto& n:names)r.push_back(field(rs,n).get(L"Value"));result.push_back(std::move(r));rs.call(L"MoveNext");}rs.call(L"Close");return result;}
    void save(const Page& p,bool add,long id,const vector<V>& values){auto rs=open(L"SELECT * FROM "+q(p.table)+L" WHERE "+(add?wstring(L"1=0"):q(p.key)+L"="+std::to_wstring(id)),true);if(add)rs.call(L"AddNew");else if(rs.get(L"EOF").truth())throw wstring(L"Запис не знайдено");for(size_t i=0;i<p.fields.size();++i){auto fld=field(rs,p.fields[i].name);fld.put(L"Value",values[i]);}rs.call(L"Update");rs.call(L"Close");}
    void remove(const Page& p,long id){auto rs=open(L"SELECT * FROM "+q(p.table)+L" WHERE "+q(p.key)+L"="+std::to_wstring(id),true);if(!rs.get(L"EOF").truth())rs.call(L"Delete",{V(1L)});rs.call(L"Close");}
};

wstring dateText(const V& a){if(a.empty())return L"";V x;check(VariantChangeType(&x.v,const_cast<VARIANT*>(&a.v),0,VT_DATE),L"Дата");SYSTEMTIME t{};if(!VariantTimeToSystemTime(x.v.date,&t))return L"";wchar_t b[32];swprintf(b,32,L"%02u.%02u.%04u",t.wDay,t.wMonth,t.wYear);return b;}
V parseDate(const wstring& s){if(s.empty())return V::null();int d,m,y;wchar_t extra;if(swscanf(s.c_str(),L"%d.%d.%d%c",&d,&m,&y,&extra)!=3||d<1||d>31||m<1||m>12||y<100||y>9999)throw wstring(L"Дата: введіть ДД.ММ.РРРР");SYSTEMTIME t{},r{};t.wDay=d;t.wMonth=m;t.wYear=y;DATE val;if(!SystemTimeToVariantTime(&t,&val)||!VariantTimeToSystemTime(val,&r)||r.wDay!=d||r.wMonth!=m||r.wYear!=y)throw wstring(L"Некоректна дата");return V::date(val);}
vector<BYTE> bytes(const V& a){if(a.v.vt!=(VT_ARRAY|VT_UI1)||!a.v.parray)return {};LONG l,h;check(SafeArrayGetLBound(a.v.parray,1,&l),L"Фото");check(SafeArrayGetUBound(a.v.parray,1,&h),L"Фото");if(h<l)return {};vector<BYTE> b(h-l+1);void* ptr=nullptr;check(SafeArrayAccessData(a.v.parray,&ptr),L"Фото");memcpy(b.data(),ptr,b.size());SafeArrayUnaccessData(a.v.parray);return b;}
V blob(const vector<BYTE>& b){if(b.empty())return V::null();V a;a.v.vt=VT_ARRAY|VT_UI1;a.v.parray=SafeArrayCreateVector(VT_UI1,0,(ULONG)b.size());if(!a.v.parray)throw wstring(L"Недостатньо пам'яті");void* ptr=nullptr;check(SafeArrayAccessData(a.v.parray,&ptr),L"Фото");memcpy(ptr,b.data(),b.size());SafeArrayUnaccessData(a.v.parray);return a;}

class App {
    Database db;
    HWND w=nullptr,head=nullptr,combo=nullptr,grid=nullptr,status=nullptr,picture=nullptr;
    HFONT font=nullptr,titleFont=nullptr;vector<HWND> dynamic,labels,buttons;vector<vector<V>> rows;vector<BYTE> photo;
    int page=0,selected=-1;bool loading=false; int chooseId=201,clearId=202;
    Page& p(){return pages[page];}
    HWND control(const wchar_t* cls,const wstring& text,DWORD style,int id=0,DWORD ex=0){HWND h=CreateWindowExW(ex,cls,text.c_str(),WS_CHILD|WS_VISIBLE|style,0,0,1,1,w,(HMENU)(INT_PTR)id,GetModuleHandleW(nullptr),nullptr);if(!h)throw wstring(L"Не вдалося створити елемент вікна");SendMessageW(h,WM_SETFONT,(WPARAM)font,TRUE);return h;}
    void place(HWND h,int x,int y,int width,int height){if(h)MoveWindow(h,x,y,std::max(1,width),std::max(1,height),TRUE);}
    HWND dyn(const wchar_t* cls,const wstring& text,DWORD style,int id=0,DWORD ex=0){auto h=control(cls,text,style,id,ex);dynamic.push_back(h);return h;}
    wstring text(HWND h){int n=GetWindowTextLengthW(h);vector<wchar_t> b(n+1);GetWindowTextW(h,b.data(),n+1);return b.data();}
    void error(const wstring& s){MessageBoxW(w,s.c_str(),L"Помилка",MB_OK|MB_ICONERROR);}
    void setPhoto(vector<BYTE> b){photo=std::move(b);if(picture)InvalidateRect(picture,nullptr,TRUE);}
    void clearFields(){selected=-1;for(auto& f:p().fields){if(f.kind==L"photo")setPhoto({});else if(f.kind==L"bool")SendMessageW(f.edit,BM_SETCHECK,BST_UNCHECKED,0);else if(f.kind==L"lookup")SendMessageW(f.edit,CB_SETCURSEL,-1,0);else SetWindowTextW(f.edit,L"");}}
    wstring display(const Field& f,const V& a){if(a.empty())return L"";if(f.kind==L"date")return dateText(a);if(f.kind==L"bool")return a.truth()?L"Так":L"Ні";if(f.kind==L"lookup"){auto id=a.integer();for(auto& x:f.options)if(x.first==id)return x.second;}return a.str();}
    void select(int index){if(index<0||index>=(int)rows.size())return;selected=index;auto& r=rows[index];for(size_t i=0;i<p().fields.size();++i){auto& f=p().fields[i];auto& a=r[i+1];if(f.kind==L"photo")setPhoto(bytes(a));else if(f.kind==L"bool")SendMessageW(f.edit,BM_SETCHECK,a.truth()?BST_CHECKED:BST_UNCHECKED,0);else if(f.kind==L"lookup"){int k=-1;if(!a.empty())for(size_t j=0;j<f.options.size();++j)if(f.options[j].first==a.integer()){k=(int)j;break;}SendMessageW(f.edit,CB_SETCURSEL,k,0);}else SetWindowTextW(f.edit,display(f,a).c_str());}}
    void load(){loading=true;try{for(auto& f:p().fields)if(f.kind==L"lookup"){f.options.clear();SendMessageW(f.edit,CB_RESETCONTENT,0,0);auto data=db.read(L"SELECT "+q(f.key)+L","+q(f.display)+L" FROM "+q(f.source)+L" ORDER BY "+q(f.key),{f.key,f.display});for(auto& r:data){f.options.push_back({r[0].integer(),r[1].str()});SendMessageW(f.edit,CB_ADDSTRING,0,(LPARAM)f.options.back().second.c_str());}}
        vector<wstring> names{p().key};for(auto& f:p().fields)names.push_back(f.name);rows=db.read(L"SELECT * FROM "+q(p().table)+L" ORDER BY "+q(p().key),names);
        ListView_DeleteAllItems(grid);while(ListView_DeleteColumn(grid,0)){};vector<int> cols;if(page==0)cols.push_back(-1);for(size_t i=0;i<p().fields.size();++i)if(p().fields[i].kind!=L"photo")cols.push_back((int)i);
        RECT r;GetClientRect(grid,&r);for(size_t j=0;j<cols.size();++j){wstring name=cols[j]<0?L"Код":p().fields[cols[j]].label;LVCOLUMNW c{};c.mask=LVCF_TEXT|LVCF_WIDTH|LVCF_SUBITEM;c.pszText=name.data();c.cx=std::max(110,(int)(r.right-24)/(int)cols.size());c.iSubItem=(int)j;ListView_InsertColumn(grid,(int)j,&c);}
        for(size_t i=0;i<rows.size();++i)for(size_t j=0;j<cols.size();++j){int k=cols[j];wstring s=k<0?rows[i][0].str():display(p().fields[k],rows[i][k+1]);if(j==0){LVITEMW it{};it.mask=LVIF_TEXT;it.iItem=(int)i;it.pszText=s.data();ListView_InsertItem(grid,&it);}else ListView_SetItemText(grid,(int)i,(int)j,s.data());}
        SetWindowTextW(status,(L"Записів: "+std::to_wstring(rows.size())+L"   |   Students.mdb   |   C++ / ADO").c_str());clearFields();if(!rows.empty()){ListView_SetItemState(grid,0,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);select(0);}loading=false;
        }catch(...){loading=false;throw;}}
    void switchPage(int n){loading=true;for(auto h:dynamic)DestroyWindow(h);dynamic.clear();labels.clear();picture=nullptr;photo.clear();page=n;for(auto& f:p().fields){labels.push_back(dyn(L"STATIC",f.label,SS_LEFT));if(f.kind==L"photo"){picture=dyn(L"STATIC",L"",SS_OWNERDRAW|WS_BORDER,203);f.edit=picture;dyn(L"BUTTON",L"Завантажити фото",BS_PUSHBUTTON,chooseId);dyn(L"BUTTON",L"Прибрати фото",BS_PUSHBUTTON,clearId);}else if(f.kind==L"lookup")f.edit=dyn(WC_COMBOBOXW,L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP);else if(f.kind==L"bool")f.edit=dyn(L"BUTTON",L"Так",BS_AUTOCHECKBOX|WS_TABSTOP);else{f.edit=dyn(L"EDIT",L"",WS_TABSTOP|(f.kind==L"memo"?ES_MULTILINE|ES_AUTOVSCROLL|WS_VSCROLL:ES_AUTOHSCROLL),0,WS_EX_CLIENTEDGE);if(f.limit)SendMessageW(f.edit,EM_SETLIMITTEXT,f.limit,0);if(f.kind==L"date")SendMessageW(f.edit,EM_SETCUEBANNER,TRUE,(LPARAM)L"ДД.ММ.РРРР (або порожньо)");}}
        layout();load();}
    V input(const Field& f){if(f.kind==L"photo")return blob(photo);if(f.kind==L"bool")return V::boolean(SendMessageW(f.edit,BM_GETCHECK,0,0)==BST_CHECKED);if(f.kind==L"lookup"){int n=(int)SendMessageW(f.edit,CB_GETCURSEL,0,0);if(n<0||n>=(int)f.options.size())throw L"Оберіть: "+f.label;return V(f.options[n].first);}wstring s=text(f.edit);if(f.kind==L"date")return parseDate(s);if(f.kind==L"int"){wchar_t* end;errno=0;long n=wcstol(s.c_str(),&end,10);if(s.empty()||*end||end==s.c_str()||errno==ERANGE)throw L"Введіть ціле число: "+f.label;return V(n);}if(f.kind==L"double"){std::replace(s.begin(),s.end(),L',',L'.');wchar_t* end;double n=wcstod(s.c_str(),&end);if(s.empty()||*end||end==s.c_str()||!std::isfinite(n))throw L"Введіть число: "+f.label;return V(n);}return s.empty()?V::null():V(s);}
    void save(bool add){if(!add&&selected<0)throw wstring(L"Оберіть запис для редагування");vector<V> values;for(auto& f:p().fields)values.push_back(input(f));long id=add?0:rows[selected][0].integer();db.save(p(),add,id,values);load();}
    void choose(){wchar_t path[MAX_PATH]{};OPENFILENAMEW of{};of.lStructSize=sizeof(of);of.hwndOwner=w;of.lpstrFile=path;of.nMaxFile=MAX_PATH;of.lpstrFilter=L"Зображення\0*.jpg;*.jpeg;*.png;*.bmp\0Усі файли\0*.*\0";of.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;if(!GetOpenFileNameW(&of))return;HANDLE h=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);if(h==INVALID_HANDLE_VALUE)throw wstring(L"Не вдалося відкрити фото");DWORD size=GetFileSize(h,nullptr);if(!size||size>5*1024*1024){CloseHandle(h);throw wstring(L"Розмір фото має бути від 1 байта до 5 МБ");}vector<BYTE> b(size);DWORD got;BOOL ok=ReadFile(h,b.data(),size,&got,nullptr);CloseHandle(h);if(!ok||got!=size)throw wstring(L"Не вдалося прочитати фото");setPhoto(std::move(b));}
    void drawPhoto(DRAWITEMSTRUCT* d){FillRect(d->hDC,&d->rcItem,(HBRUSH)(COLOR_WINDOW+1));if(photo.empty()){RECT r=d->rcItem;DrawTextW(d->hDC,L"Немає фото",-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);return;}HGLOBAL mem=GlobalAlloc(GMEM_MOVEABLE,photo.size());if(!mem)return;void* data=GlobalLock(mem);if(!data){GlobalFree(mem);return;}memcpy(data,photo.data(),photo.size());GlobalUnlock(mem);IStream* stream=nullptr;if(FAILED(CreateStreamOnHGlobal(mem,TRUE,&stream))){GlobalFree(mem);return;}{Gdiplus::Image image(stream);if(image.GetLastStatus()==Gdiplus::Ok&&image.GetWidth()&&image.GetHeight()){int w=d->rcItem.right-d->rcItem.left,h=d->rcItem.bottom-d->rcItem.top;double s=std::min((double)w/image.GetWidth(),(double)h/image.GetHeight());int iw=(int)(image.GetWidth()*s),ih=(int)(image.GetHeight()*s);Gdiplus::Graphics g(d->hDC);g.DrawImage(&image,d->rcItem.left+(w-iw)/2,d->rcItem.top+(h-ih)/2,iw,ih);}}stream->Release();}
    void layout(){if(!grid)return;RECT r;GetClientRect(w,&r);int W=r.right,H=r.bottom;place(head,16,12,W-32,32);place(combo,16,52,W-32,250);int gh=std::max(140,H/3-30);place(grid,16,88,W-32,gh);int y=100+gh;int bottom=H-58;for(size_t i=0;i<p().fields.size()&&i<labels.size();++i){auto& f=p().fields[i];place(labels[i],20,y+5,205,28);int height=28;if(f.kind==L"memo")height=std::max(45,bottom-y-8);if(f.kind==L"photo"){height=std::max(55,std::min(125,bottom-y-5));place(picture,225,y,150,height);place(GetDlgItem(w,chooseId),387,y,155,32);place(GetDlgItem(w,clearId),550,y,135,32);}else place(f.edit,225,y,W-245,f.kind==L"lookup"?210:height);y+=height+9;}int x=16;for(auto b:buttons){int bw=GetDlgCtrlID(b)==104?150:112;place(b,x,H-45,bw,32);x+=bw+8;}place(status,x+8,H-39,W-x-20,28);}
    void init(){font=CreateFontW(-17,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,0,0,L"Segoe UI");titleFont=CreateFontW(-23,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,0,0,L"Segoe UI");head=control(L"STATIC",L"База даних студентів та AR-об'єктів | ІК-52 | C++",SS_LEFT);SendMessageW(head,WM_SETFONT,(WPARAM)titleFont,TRUE);combo=control(WC_COMBOBOXW,L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,101);for(auto& p:pages)SendMessageW(combo,CB_ADDSTRING,0,(LPARAM)p.label.c_str());SendMessageW(combo,CB_SETCURSEL,0,0);grid=control(WC_LISTVIEWW,L"",LVS_REPORT|LVS_SINGLESEL|LVS_SHOWSELALWAYS|WS_TABSTOP,102,WS_EX_CLIENTEDGE);ListView_SetExtendedListViewStyle(grid,LVS_EX_FULLROWSELECT|LVS_EX_GRIDLINES);int ids[]={103,105,104,106,107};const wchar_t* names[]={L"Новий запис",L"Додати",L"Зберегти зміни",L"Видалити",L"Оновити"};for(int i=0;i<5;i++)buttons.push_back(control(L"BUTTON",names[i],BS_PUSHBUTTON|WS_TABSTOP,ids[i]));status=control(L"STATIC",L"",SS_LEFT);switchPage(0);}
public:
    explicit App(const wstring& path):db(path){}
    ~App(){if(font)DeleteObject(font);if(titleFont)DeleteObject(titleFont);}
    static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM wp,LPARAM lp){App* a=(App*)GetWindowLongPtrW(h,GWLP_USERDATA);if(m==WM_NCCREATE){a=(App*)((CREATESTRUCTW*)lp)->lpCreateParams;a->w=h;SetWindowLongPtrW(h,GWLP_USERDATA,(LONG_PTR)a);}if(!a)return DefWindowProcW(h,m,wp,lp);try{switch(m){case WM_CREATE:a->init();return 0;case WM_SIZE:a->layout();return 0;case WM_GETMINMAXINFO:((MINMAXINFO*)lp)->ptMinTrackSize={950,730};return 0;case WM_DRAWITEM:if(wp==203){a->drawPhoto((DRAWITEMSTRUCT*)lp);return TRUE;}break;case WM_NOTIFY:if(!a->loading&&((NMHDR*)lp)->idFrom==102&&((NMHDR*)lp)->code==LVN_ITEMCHANGED){auto n=(NMLISTVIEW*)lp;if((n->uNewState&LVIS_SELECTED)&&!(n->uOldState&LVIS_SELECTED))a->select(n->iItem);}return 0;case WM_COMMAND:{int id=LOWORD(wp);if(id==101&&HIWORD(wp)==CBN_SELCHANGE){a->switchPage((int)SendMessageW(a->combo,CB_GETCURSEL,0,0));return 0;}if(HIWORD(wp)!=BN_CLICKED)return 0;switch(id){case 103:ListView_SetItemState(a->grid,-1,0,LVIS_SELECTED);a->clearFields();break;case 104:a->save(false);break;case 105:a->save(true);break;case 106:if(a->selected>=0&&MessageBoxW(h,L"Видалити вибраний запис?",L"Підтвердження",MB_YESNO|MB_ICONQUESTION)==IDYES){a->db.remove(a->p(),a->rows[a->selected][0].integer());a->load();}break;case 107:a->load();break;case 201:a->choose();break;case 202:a->setPhoto({});break;}return 0;}case WM_DESTROY:PostQuitMessage(0);return 0;}}catch(const wstring& e){a->error(e);if(m==WM_CREATE)return -1;}catch(...){a->error(L"Неочікувана помилка");if(m==WM_CREATE)return -1;}return DefWindowProcW(h,m,wp,lp);}
    int run(HINSTANCE instance){WNDCLASSW cls{};cls.lpfnWndProc=proc;cls.hInstance=instance;cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);cls.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);cls.lpszClassName=L"Lab13CppWindow";RegisterClassW(&cls);HWND h=CreateWindowExW(0,cls.lpszClassName,L"Практичне заняття №13 — C++ / ADO",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1170,810,nullptr,nullptr,instance,this);if(!h)return 1;ShowWindow(h,SW_SHOWMAXIMIZED);UpdateWindow(h);MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}return 0;}
};
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,LPWSTR,int){HRESULT hr=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);if(FAILED(hr))return 1;INITCOMMONCONTROLSEX cc{sizeof(cc),ICC_LISTVIEW_CLASSES|ICC_STANDARD_CLASSES};InitCommonControlsEx(&cc);Gdiplus::GdiplusStartupInput gi;ULONG_PTR token=0;Gdiplus::GdiplusStartup(&token,&gi,nullptr);int result=1;try{wchar_t path[32768];GetModuleFileNameW(nullptr,path,32768);wstring dbpath=path;dbpath=dbpath.substr(0,dbpath.find_last_of(L"\\/")+1)+L"Students.mdb";if(GetFileAttributesW(dbpath.c_str())==INVALID_FILE_ATTRIBUTES)throw wstring(L"Покладіть Lab13.exe поруч із Students.mdb у папку Lab13.");App app(dbpath);result=app.run(inst);}catch(const wstring& e){MessageBoxW(nullptr,e.c_str(),L"Помилка запуску",MB_OK|MB_ICONERROR);}catch(...){MessageBoxW(nullptr,L"Неочікувана помилка запуску",L"Помилка",MB_OK|MB_ICONERROR);}if(token)Gdiplus::GdiplusShutdown(token);CoUninitialize();return result;}
