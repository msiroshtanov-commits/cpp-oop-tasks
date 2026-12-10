// Практичне заняття №14. Сіроштанов Максим Володимирович, ІК-52.
// Native C++17, Win32 API, COM/ADO, Microsoft Jet 4.0 (x86).
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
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
    // ADO-запит із динамічним отриманням назв і типів полів.
    vector<vector<V>> query(const wstring& sql,vector<wstring>& names){
        auto rs=open(sql); Dispatch fs(rs.get(L"Fields"));long n=fs.get(L"Count").integer(); names.clear();
        for(long i=0;i<n;++i){Dispatch fld(fs.get(L"Item",{V(i)}));names.push_back(fld.get(L"Name").str());}
        vector<vector<V>> result;while(!rs.get(L"EOF").truth()){vector<V> r;for(long i=0;i<n;++i){Dispatch fld(fs.get(L"Item",{V(i)}));r.push_back(fld.get(L"Value"));}result.push_back(std::move(r));rs.call(L"MoveNext");}rs.call(L"Close");return result;
    }
    void save(const Page& p,bool add,long id,const vector<V>& values){auto rs=open(L"SELECT * FROM "+q(p.table)+L" WHERE "+(add?wstring(L"1=0"):q(p.key)+L"="+std::to_wstring(id)),true);if(add)rs.call(L"AddNew");else if(rs.get(L"EOF").truth())throw wstring(L"Запис не знайдено");for(size_t i=0;i<p.fields.size();++i){auto fld=field(rs,p.fields[i].name);fld.put(L"Value",values[i]);}rs.call(L"Update");rs.call(L"Close");}
    void remove(const Page& p,long id){auto rs=open(L"SELECT * FROM "+q(p.table)+L" WHERE "+q(p.key)+L"="+std::to_wstring(id),true);if(!rs.get(L"EOF").truth())rs.call(L"Delete",{V(1L)});rs.call(L"Close");}
};

wstring dateText(const V& a){if(a.empty())return L"";V x;check(VariantChangeType(&x.v,const_cast<VARIANT*>(&a.v),0,VT_DATE),L"Дата");SYSTEMTIME t{};if(!VariantTimeToSystemTime(x.v.date,&t))return L"";wchar_t b[32];swprintf(b,32,L"%02u.%02u.%04u",t.wDay,t.wMonth,t.wYear);return b;}
V parseDate(const wstring& s){if(s.empty())return V::null();int d,m,y;wchar_t extra;if(swscanf(s.c_str(),L"%d.%d.%d%c",&d,&m,&y,&extra)!=3||d<1||d>31||m<1||m>12||y<100||y>9999)throw wstring(L"Дата: введіть ДД.ММ.РРРР");SYSTEMTIME t{},r{};t.wDay=d;t.wMonth=m;t.wYear=y;DATE val;if(!SystemTimeToVariantTime(&t,&val)||!VariantTimeToSystemTime(val,&r)||r.wDay!=d||r.wMonth!=m||r.wYear!=y)throw wstring(L"Некоректна дата");return V::date(val);}
vector<BYTE> bytes(const V& a){if(a.v.vt!=(VT_ARRAY|VT_UI1)||!a.v.parray)return {};LONG l,h;check(SafeArrayGetLBound(a.v.parray,1,&l),L"Фото");check(SafeArrayGetUBound(a.v.parray,1,&h),L"Фото");if(h<l)return {};vector<BYTE> b(h-l+1);void* ptr=nullptr;check(SafeArrayAccessData(a.v.parray,&ptr),L"Фото");memcpy(b.data(),ptr,b.size());SafeArrayUnaccessData(a.v.parray);return b;}
V blob(const vector<BYTE>& b){if(b.empty())return V::null();V a;a.v.vt=VT_ARRAY|VT_UI1;a.v.parray=SafeArrayCreateVector(VT_UI1,0,(ULONG)b.size());if(!a.v.parray)throw wstring(L"Недостатньо пам'яті");void* ptr=nullptr;check(SafeArrayAccessData(a.v.parray,&ptr),L"Фото");memcpy(ptr,b.data(),b.size());SafeArrayUnaccessData(a.v.parray);return a;}


// SQL, підстановки, головна/підлегла таблиця, обчислювані поля, агрегати.
struct QueryPreset {wstring title, sql;};
const vector<QueryPreset> presets={
 {L"1. Касети: усі записи",L"SELECT [Код_кассеты] AS [Код касети], [Наим_кассеты] AS [Назва касети], [Тип_кассеты] AS [Тип касети], [Цена] AS [Ціна] FROM [Касети]"},
 {L"2. Прайс-лист: обчислюване поле",L"SELECT [Наим_кассеты] AS [Касета], [Цена] AS [Ціна], [Наим_кассеты] & ' - ' & [Цена] & ' грн' AS [Прайс-лист] FROM [Касети]"},
 {L"3. Прокат: касета, клієнт, ціна та сума",L"SELECT r.[Код_опер] AS [Операція], c.[Наим_кассеты] AS [Касета], k.[ФИО] AS [Клієнт], c.[Цена] AS [Ціна], r.[Кол_Копий] AS [Копії], c.[Цена]*r.[Кол_Копий] AS [Сума] FROM ([Пункт прокату] AS r INNER JOIN [Касети] AS c ON r.[Код_кассеты]=c.[Код_кассеты]) INNER JOIN [Клієнт] AS k ON r.[Код_Клиента]=k.[Код_клиента]"},
 {L"4. Підлеглі записи за касетою (код 1)",L"SELECT r.[Код_опер] AS [Операція], c.[Наим_кассеты] AS [Касета], r.[Дата_Выдачи] AS [Дата видачі], r.[Кол_Копий] AS [Копії] FROM [Пункт прокату] AS r INNER JOIN [Касети] AS c ON r.[Код_кассеты]=c.[Код_кассеты] WHERE c.[Код_кассеты]=1"},
 {L"5. Підлеглі записи за клієнтом (код 1)",L"SELECT r.[Код_опер] AS [Операція], k.[ФИО] AS [Клієнт], r.[Дата_Приема] AS [Дата приймання], r.[Кол_Копий] AS [Копії] FROM [Пункт прокату] AS r INNER JOIN [Клієнт] AS k ON r.[Код_Клиента]=k.[Код_клиента] WHERE k.[Код_клиента]=1"},
 {L"6. Пошук за двома полями: дата і клієнт",L"SELECT * FROM [Пункт прокату] WHERE [Дата_Приема]=#12/03/2026# AND [Код_Клиента]=1"},
 {L"7. Lookup: назва і тип касети -> код і ціна",L"SELECT [Код_кассеты] AS [Код], [Цена] AS [Ціна] FROM [Касети] WHERE [Наим_кассеты]='Титанік' AND [Тип_кассеты]='Художній'"},
 {L"8. GROUP BY: кількість і максимум копій",L"SELECT [Код_кассеты] AS [Код касети], Count(*) AS [Операцій], Max([Кол_Копий]) AS [Максимум копій] FROM [Пункт прокату] GROUP BY [Код_кассеты]"},
 {L"9. GROUP BY: сума копій за клієнтом",L"SELECT k.[Код_клиента] AS [Код], k.[ФИО] AS [Клієнт], Sum(r.[Кол_Копий]) AS [Усього копій] FROM [Клієнт] AS k INNER JOIN [Пункт прокату] AS r ON k.[Код_клиента]=r.[Код_Клиента] GROUP BY k.[Код_клиента], k.[ФИО]"},
 {L"10. AR: категорія, 3D-об'єкт, сценарій",L"SELECT c.[Назва] AS [Категорія], o.[Назва] AS [3D-об'єкт], o.[Формат] AS [Формат], a.[Назва] AS [Сценарій], a.[Дата] AS [Дата] FROM ([Категорії] AS c INNER JOIN [3D-об'єкти] AS o ON c.[Код]=o.[Категорія]) INNER JOIN [AR-сценарії] AS a ON o.[Код]=a.[Об'єкт]"},
 {L"11. AR: кількість моделей за категорією",L"SELECT c.[Назва] AS [Категорія], Count(o.[Код]) AS [Моделей] FROM [Категорії] AS c LEFT JOIN [3D-об'єкти] AS o ON c.[Код]=o.[Категорія] GROUP BY c.[Код], c.[Назва]"},
 {L"12. AR: активні сценарії за датою",L"SELECT [Назва], [Дата], [Активний] FROM [AR-сценарії] WHERE [Активний]=True ORDER BY [Дата] DESC"},
 {L"13. Ціни: мінімум, максимум, середнє",L"SELECT Min([Цена]) AS [Мінімум], Max([Цена]) AS [Максимум], Avg([Цена]) AS [Середнє] FROM [Касети]"}
};
class QueryWindow {
    Database& db; wstring initial; HWND w=nullptr,combo=nullptr,sql=nullptr,grid=nullptr,status=nullptr,runBtn=nullptr,closeBtn=nullptr,label=nullptr; HFONT font=nullptr;
    HWND add(const wchar_t* cls,const wchar_t* title,DWORD style,int id=0,DWORD ex=0){HWND h=CreateWindowExW(ex,cls,title,WS_CHILD|WS_VISIBLE|style,0,0,1,1,w,(HMENU)(INT_PTR)id,GetModuleHandleW(nullptr),nullptr);if(!h)throw wstring(L"Помилка створення SQL-вікна");SendMessageW(h,WM_SETFONT,(WPARAM)font,TRUE);return h;}
    void layout(){if(!grid)return;RECT r;GetClientRect(w,&r);int W=r.right,H=r.bottom;MoveWindow(label,16,10,W-32,25,TRUE);MoveWindow(combo,16,40,W-32,300,TRUE);MoveWindow(sql,16,80,W-32,120,TRUE);MoveWindow(runBtn,16,211,190,32,TRUE);MoveWindow(closeBtn,216,211,130,32,TRUE);MoveWindow(status,360,215,W-376,28,TRUE);MoveWindow(grid,16,254,W-32,std::max(60,H-270),TRUE);}
    void setPreset(){int i=(int)SendMessageW(combo,CB_GETCURSEL,0,0);if(i>=0&&i<(int)presets.size())SetWindowTextW(sql,presets[i].sql.c_str());else if(i==(int)presets.size()&&!initial.empty())SetWindowTextW(sql,initial.c_str());}
    void execute(){int n=GetWindowTextLengthW(sql);vector<wchar_t> b(n+1);GetWindowTextW(sql,b.data(),n+1);wstring query=b.data();auto pos=query.find_first_not_of(L" \r\n\t");if(pos==wstring::npos)throw wstring(L"Введіть SELECT-запит");query=query.substr(pos);wstring upper=query;CharUpperBuffW(upper.data(),(DWORD)upper.size());for(auto& ch:upper)if(ch==L'\r'||ch==L'\n'||ch==L'\t')ch=L' ';if(upper.substr(0,7)!=L"SELECT "||upper.find(L" INTO ")!=wstring::npos||upper.find(L';')!=wstring::npos)throw wstring(L"Дозволено один SELECT без INTO та крапки з комою");vector<wstring> names;auto data=db.query(query,names);ListView_DeleteAllItems(grid);while(ListView_DeleteColumn(grid,0)){};RECT r;GetClientRect(grid,&r);for(size_t j=0;j<names.size();++j){LVCOLUMNW c{};c.mask=LVCF_TEXT|LVCF_WIDTH|LVCF_SUBITEM;c.pszText=names[j].data();c.cx=std::max(125,(int)(r.right-24)/std::max(1,(int)names.size()));c.iSubItem=(int)j;ListView_InsertColumn(grid,(int)j,&c);}for(size_t i=0;i<data.size();++i)for(size_t j=0;j<names.size();++j){auto& a=data[i][j];wstring t=a.v.vt==VT_DATE?dateText(a):a.v.vt==VT_BOOL?(a.truth()?L"Так":L"Ні"):(a.v.vt&VT_ARRAY)?L"[Двійкові дані]":a.str();if(j==0){LVITEMW it{};it.mask=LVIF_TEXT;it.iItem=(int)i;it.pszText=t.data();ListView_InsertItem(grid,&it);}else ListView_SetItemText(grid,(int)i,(int)j,t.data());}SetWindowTextW(status,(L"Результат: "+std::to_wstring(data.size())+L" записів").c_str());}
    void init(){font=CreateFontW(-17,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,0,0,L"Segoe UI");label=add(L"STATIC",L"SQL-запити, зв'язки та обчислювані поля | ADO",SS_LEFT);combo=add(WC_COMBOBOXW,L"",CBS_DROPDOWNLIST|WS_VSCROLL,301);for(auto& p:presets)SendMessageW(combo,CB_ADDSTRING,0,(LPARAM)p.title.c_str());SendMessageW(combo,CB_SETCURSEL,0,0);sql=add(L"EDIT",L"",ES_MULTILINE|ES_AUTOVSCROLL|WS_VSCROLL|WS_TABSTOP,302,WS_EX_CLIENTEDGE);runBtn=add(L"BUTTON",L"Виконати SELECT",BS_PUSHBUTTON,303);closeBtn=add(L"BUTTON",L"Закрити",BS_PUSHBUTTON,304);status=add(L"STATIC",L"",SS_LEFT);grid=add(WC_LISTVIEWW,L"",LVS_REPORT|LVS_SINGLESEL|LVS_SHOWSELALWAYS,305,WS_EX_CLIENTEDGE);ListView_SetExtendedListViewStyle(grid,LVS_EX_FULLROWSELECT|LVS_EX_GRIDLINES);setPreset();if(!initial.empty()){SendMessageW(combo,CB_ADDSTRING,0,(LPARAM)L"Пов’язані записи вибраного об’єкта");SendMessageW(combo,CB_SETCURSEL,presets.size(),0);SetWindowTextW(sql,initial.c_str());}layout();}
    static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM wp,LPARAM lp){auto a=(QueryWindow*)GetWindowLongPtrW(h,GWLP_USERDATA);if(m==WM_NCCREATE){a=(QueryWindow*)((CREATESTRUCTW*)lp)->lpCreateParams;a->w=h;SetWindowLongPtrW(h,GWLP_USERDATA,(LONG_PTR)a);}if(!a)return DefWindowProcW(h,m,wp,lp);try{switch(m){case WM_CREATE:a->init();return 0;case WM_SIZE:a->layout();return 0;case WM_GETMINMAXINFO:((MINMAXINFO*)lp)->ptMinTrackSize={820,550};return 0;case WM_COMMAND:if(LOWORD(wp)==301&&HIWORD(wp)==CBN_SELCHANGE)a->setPreset();else if(LOWORD(wp)==303&&HIWORD(wp)==BN_CLICKED)a->execute();else if(LOWORD(wp)==304&&HIWORD(wp)==BN_CLICKED)DestroyWindow(h);return 0;case WM_DESTROY:a->w=nullptr;return 0;}}catch(const wstring& e){MessageBoxW(h,e.c_str(),L"Помилка SQL",MB_OK|MB_ICONERROR);if(m==WM_CREATE)return -1;}catch(...){MessageBoxW(h,L"Неочікувана помилка",L"Помилка SQL",MB_OK|MB_ICONERROR);if(m==WM_CREATE)return -1;}return DefWindowProcW(h,m,wp,lp);}
public:
    explicit QueryWindow(Database& d,wstring query=L""):db(d),initial(std::move(query)){} ~QueryWindow(){if(font)DeleteObject(font);}
    void show(HWND owner){HINSTANCE inst=GetModuleHandleW(nullptr);WNDCLASSW c{};c.lpfnWndProc=proc;c.hInstance=inst;c.hCursor=LoadCursorW(nullptr,IDC_ARROW);c.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);c.lpszClassName=L"Lab14QueryWindow";RegisterClassW(&c);HWND h=CreateWindowExW(0,c.lpszClassName,L"Практичне №14 — SQL / ADO",WS_OVERLAPPEDWINDOW|WS_VISIBLE,CW_USEDEFAULT,CW_USEDEFAULT,1080,680,owner,nullptr,inst,this);if(!h)return;EnableWindow(owner,FALSE);ShowWindow(h,SW_SHOWMAXIMIZED);MSG m;while(w){int r=GetMessageW(&m,nullptr,0,0);if(r<=0){if(w)DestroyWindow(w);if(r==0)PostQuitMessage((int)m.wParam);break;}TranslateMessage(&m);DispatchMessageW(&m);}EnableWindow(owner,TRUE);SetActiveWindow(owner);}
};

wstring sqlQuote(const wstring& s){wstring out=L"'";for(wchar_t c:s){out+=c;if(c==L'\'')out+=c;}return out+L"'";}
wstring dateLiteral(const wstring& s){auto d=parseDate(s);if(d.empty())throw wstring(L"Введіть дату");SYSTEMTIME t{};VariantTimeToSystemTime(d.v.date,&t);wchar_t b[40];swprintf(b,40,L"#%02u/%02u/%04u#",t.wMonth,t.wDay,t.wYear);return b;}
wstring numericLiteral(wstring s,bool integer){std::replace(s.begin(),s.end(),L',',L'.');wchar_t* end=nullptr;errno=0;if(integer){long n=wcstol(s.c_str(),&end,10);if(s.empty()||end==s.c_str()||*end||errno==ERANGE)throw wstring(L"Введіть ціле число");return std::to_wstring(n);}double n=wcstod(s.c_str(),&end);if(s.empty()||end==s.c_str()||*end||!std::isfinite(n)||errno==ERANGE)throw wstring(L"Введіть число");wchar_t b[80];swprintf(b,80,L"%.15g",n);return b;}

class App {
    Database db;
    HWND w=nullptr,head=nullptr,combo=nullptr,grid=nullptr,status=nullptr,picture=nullptr;
    HFONT font=nullptr,titleFont=nullptr;vector<HWND> dynamic,labels,buttons;vector<vector<V>> rows;vector<BYTE> photo;
    int page=0,selected=-1;bool loading=false; int chooseId=201,clearId=202;
    HWND fieldPick=nullptr,opPick=nullptr,criterion=nullptr,sqlButton=nullptr,navStatus=nullptr;
    vector<HWND> tools,nav; vector<int> searchFields;wstring filterSql,sortSql;
    bool inserting=false;
    Page& p(){return pages[page];}
    HWND control(const wchar_t* cls,const wstring& text,DWORD style,int id=0,DWORD ex=0){HWND h=CreateWindowExW(ex,cls,text.c_str(),WS_CHILD|WS_VISIBLE|style,0,0,1,1,w,(HMENU)(INT_PTR)id,GetModuleHandleW(nullptr),nullptr);if(!h)throw wstring(L"Не вдалося створити елемент вікна");SendMessageW(h,WM_SETFONT,(WPARAM)font,TRUE);return h;}
    void place(HWND h,int x,int y,int width,int height){if(h)MoveWindow(h,x,y,std::max(1,width),std::max(1,height),TRUE);}
    HWND dyn(const wchar_t* cls,const wstring& text,DWORD style,int id=0,DWORD ex=0){auto h=control(cls,text,style,id,ex);dynamic.push_back(h);return h;}
    wstring text(HWND h){int n=GetWindowTextLengthW(h);vector<wchar_t> b(n+1);GetWindowTextW(h,b.data(),n+1);return b.data();}
    void error(const wstring& s){MessageBoxW(w,s.c_str(),L"Помилка",MB_OK|MB_ICONERROR);}
    void setPhoto(vector<BYTE> b){photo=std::move(b);if(picture)InvalidateRect(picture,nullptr,TRUE);}
    void clearFields(){selected=-1;for(auto& f:p().fields){if(f.kind==L"photo")setPhoto({});else if(f.kind==L"bool")SendMessageW(f.edit,BM_SETCHECK,BST_UNCHECKED,0);else if(f.kind==L"lookup")SendMessageW(f.edit,CB_SETCURSEL,-1,0);else SetWindowTextW(f.edit,L"");}}
    wstring display(const Field& f,const V& a){if(a.empty())return L"";if(f.kind==L"date")return dateText(a);if(f.kind==L"bool")return a.truth()?L"Так":L"Ні";if(f.kind==L"lookup"){auto id=a.integer();for(auto& x:f.options)if(x.first==id)return x.second;}return a.str();}
    void select(int index){if(index<0||index>=(int)rows.size())return;selected=index;inserting=false;if(navStatus)SetWindowTextW(navStatus,(L"Запис "+std::to_wstring(index+1)+L" із "+std::to_wstring(rows.size())).c_str());auto& r=rows[index];for(size_t i=0;i<p().fields.size();++i){auto& f=p().fields[i];auto& a=r[i+1];if(f.kind==L"photo")setPhoto(bytes(a));else if(f.kind==L"bool")SendMessageW(f.edit,BM_SETCHECK,a.truth()?BST_CHECKED:BST_UNCHECKED,0);else if(f.kind==L"lookup"){int k=-1;if(!a.empty())for(size_t j=0;j<f.options.size();++j)if(f.options[j].first==a.integer()){k=(int)j;break;}SendMessageW(f.edit,CB_SETCURSEL,k,0);}else SetWindowTextW(f.edit,display(f,a).c_str());}}
    // Аналог Field Editor: метадані полів визначають заголовок, тип та пошук.
    void refreshFields(){searchFields.clear();SendMessageW(fieldPick,CB_RESETCONTENT,0,0);for(size_t i=0;i<p().fields.size();++i){auto& f=p().fields[i];if(f.kind==L"photo"||f.kind==L"memo")continue;searchFields.push_back((int)i);SendMessageW(fieldPick,CB_ADDSTRING,0,(LPARAM)f.label.c_str());}SendMessageW(fieldPick,CB_SETCURSEL,0,0);SetWindowTextW(criterion,L"");filterSql.clear();sortSql.clear();}
    Field& picked(){int i=(int)SendMessageW(fieldPick,CB_GETCURSEL,0,0);if(i<0||i>=(int)searchFields.size())throw wstring(L"Оберіть поле");return p().fields[searchFields[i]];}
    wstring literal(const Field& f,const wstring& s){if(f.kind==L"date")return dateLiteral(s);if(f.kind==L"int"||f.kind==L"double")return numericLiteral(s,f.kind==L"int");if(f.kind==L"bool"){wstring v=s;CharLowerBuffW(v.data(),(DWORD)v.size());if(v==L"так"||v==L"true"||v==L"1")return L"True";if(v==L"ні"||v==L"false"||v==L"0")return L"False";throw wstring(L"Для логічного поля введіть Так або Ні");}return sqlQuote(s);}
    wstring condition(){auto& f=picked();wstring val=text(criterion);if(val.empty())throw wstring(L"Введіть значення для пошуку або фільтра");int op=(int)SendMessageW(opPick,CB_GETCURSEL,0,0);wstring name=q(f.name), expr;Field compare=f;if(f.kind==L"lookup"){compare.kind=L"text";name=q(f.display);}if(op==1||op==2){if(compare.kind!=L"text")throw wstring(L"Для чисел, дат і логічних полів виберіть точний збіг або порівняння");expr=name+L" LIKE "+sqlQuote(op==1?val+L"%":L"%"+val+L"%");}else if(op==5){auto sep=val.find(L';');if(sep==wstring::npos)throw wstring(L"Введіть межі через ; (наприклад 20;50)");expr=name+L" BETWEEN "+literal(compare,val.substr(0,sep))+L" AND "+literal(compare,val.substr(sep+1));}else{if(compare.kind==L"bool"&&op!=0)throw wstring(L"Для логічного поля виберіть точний збіг");expr=name+(op==3?L" >= ":op==4?L" <= ":L" = ")+literal(compare,val);}if(f.kind==L"lookup")return q(f.name)+L" IN (SELECT "+q(f.key)+L" FROM "+q(f.source)+L" WHERE "+expr+L")";return expr;}
    wstring baseWhere()const{return filterSql.empty()?L"":L" WHERE "+filterSql;}
    void selectRow(int i){if(i<0||i>=(int)rows.size())return;ListView_SetItemState(grid,-1,0,LVIS_SELECTED|LVIS_FOCUSED);ListView_SetItemState(grid,i,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);ListView_EnsureVisible(grid,i,FALSE);select(i);}
    void navigate(int cmd){if(rows.empty())return;int i=selected<0?0:selected;selectRow(cmd==0?0:cmd==1?std::max(0,i-1):cmd==2?std::min((int)rows.size()-1,i+1):(int)rows.size()-1);}
    void sort(bool desc){auto& f=picked();if(f.kind==L"lookup")throw wstring(L"Для сортування за назвою пов’язаної таблиці скористайтеся SQL / Зв’язки та ORDER BY");wstring prev=sortSql;sortSql=q(f.name)+(desc?L" DESC":L" ASC");try{load();}catch(...){sortSql=prev;throw;}}
    void filter(){auto expr=condition();auto prev=filterSql;filterSql=expr;try{load();}catch(...){filterSql=prev;throw;}}
    void findRecord(){auto expr=condition();auto found=db.read(L"SELECT "+q(p().key)+L" FROM "+q(p().table)+L" WHERE ("+expr+L")"+(filterSql.empty()?L"":L" AND ("+filterSql+L")"),{p().key});for(size_t i=0;i<rows.size();++i)for(auto& r:found)if(rows[i][0].integer()==r[0].integer()){selectRow((int)i);SetWindowTextW(navStatus,L"Пошук: запис знайдено");return;}SetWindowTextW(navStatus,L"Пошук: не знайдено");}
    void related(){if(selected<0)throw wstring(L"Спочатку виберіть запис головної таблиці");wstring code=std::to_wstring(rows[selected][0].integer()),query;
        if(page==1)query=L"SELECT [Назва] AS [3D-об’єкт], [Формат], [Опис] FROM [3D-об'єкти] WHERE [Категорія]="+code;
        else if(page==2)query=L"SELECT [Назва] AS [Сценарій], [Дата], [Активний], [Опис] FROM [AR-сценарії] WHERE [Об'єкт]="+code;
        else if(page==4)query=L"SELECT r.[Код_опер] AS [Операція], c.[Наим_кассеты] AS [Касета], r.[Дата_Выдачи] AS [Дата видачі], r.[Кол_Копий] AS [Копії] FROM [Пункт прокату] AS r INNER JOIN [Касети] AS c ON r.[Код_кассеты]=c.[Код_кассеты] WHERE c.[Код_кассеты]="+code;
        else if(page==5)query=L"SELECT r.[Код_опер] AS [Операція], k.[ФИО] AS [Клієнт], r.[Дата_Приема] AS [Дата приймання], r.[Кол_Копий] AS [Копії] FROM [Пункт прокату] AS r INNER JOIN [Клієнт] AS k ON r.[Код_Клиента]=k.[Код_клиента] WHERE k.[Код_клиента]="+code;
        else throw wstring(L"Виберіть головну таблицю: Категорії, 3D-об’єкти, Касети або Клієнти");QueryWindow qw(db,query);qw.show(w);}
    void cancelEdit(){if(selected>=0)select(selected);else if(!rows.empty())selectRow(0);else clearFields();inserting=false;SetWindowTextW(navStatus,L"Зміни скасовано");}
    void newRecord(){ListView_SetItemState(grid,-1,0,LVIS_SELECTED);clearFields();inserting=true;SYSTEMTIME t{};GetLocalTime(&t);wchar_t b[32];swprintf(b,32,L"%02u.%02u.%04u",t.wDay,t.wMonth,t.wYear);for(auto& f:p().fields){if(f.kind==L"date"&&(f.name==L"Дата"||f.name==L"Дата_Выдачи"))SetWindowTextW(f.edit,b);if(f.name==L"Кол_Копий")SetWindowTextW(f.edit,L"1");if(f.name==L"Група")SetWindowTextW(f.edit,L"ІК-52");}SetWindowTextW(navStatus,L"Режим вставки: заповніть поля й збережіть");}
    void load(){loading=true;try{for(auto& f:p().fields)if(f.kind==L"lookup"){f.options.clear();SendMessageW(f.edit,CB_RESETCONTENT,0,0);auto data=db.read(L"SELECT "+q(f.key)+L","+q(f.display)+L" FROM "+q(f.source)+L" ORDER BY "+q(f.key),{f.key,f.display});for(auto& r:data){f.options.push_back({r[0].integer(),r[1].str()});SendMessageW(f.edit,CB_ADDSTRING,0,(LPARAM)f.options.back().second.c_str());}}
        vector<wstring> names{p().key};for(auto& f:p().fields)names.push_back(f.name);rows=db.read(L"SELECT * FROM "+q(p().table)+baseWhere()+L" ORDER BY "+(sortSql.empty()?q(p().key):sortSql),names);
        ListView_DeleteAllItems(grid);while(ListView_DeleteColumn(grid,0)){};vector<int> cols;if(page==0)cols.push_back(-1);for(size_t i=0;i<p().fields.size();++i)if(p().fields[i].kind!=L"photo")cols.push_back((int)i);
        RECT r;GetClientRect(grid,&r);for(size_t j=0;j<cols.size();++j){wstring name=cols[j]<0?L"Код":p().fields[cols[j]].label;LVCOLUMNW c{};c.mask=LVCF_TEXT|LVCF_WIDTH|LVCF_SUBITEM;c.pszText=name.data();c.cx=std::max(110,(int)(r.right-24)/(int)cols.size());c.iSubItem=(int)j;ListView_InsertColumn(grid,(int)j,&c);}
        for(size_t i=0;i<rows.size();++i)for(size_t j=0;j<cols.size();++j){int k=cols[j];wstring s=k<0?rows[i][0].str():display(p().fields[k],rows[i][k+1]);if(j==0){LVITEMW it{};it.mask=LVIF_TEXT;it.iItem=(int)i;it.pszText=s.data();ListView_InsertItem(grid,&it);}else ListView_SetItemText(grid,(int)i,(int)j,s.data());}
        SetWindowTextW(status,(L"Записів: "+std::to_wstring(rows.size())+(filterSql.empty()?L"   |   Усі записи":L"   |   Фільтр активний")+wstring(L"   |   C++ / ADO")).c_str());clearFields();inserting=false;if(navStatus)SetWindowTextW(navStatus,L"Немає записів");if(!rows.empty()){ListView_SetItemState(grid,0,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);select(0);}loading=false;
        }catch(...){loading=false;throw;}}
    void switchPage(int n){loading=true;for(auto h:dynamic)DestroyWindow(h);dynamic.clear();labels.clear();picture=nullptr;photo.clear();page=n;for(auto& f:p().fields){labels.push_back(dyn(L"STATIC",f.label,SS_LEFT));if(f.kind==L"photo"){picture=dyn(L"STATIC",L"",SS_OWNERDRAW|WS_BORDER,203);f.edit=picture;dyn(L"BUTTON",L"Завантажити фото",BS_PUSHBUTTON,chooseId);dyn(L"BUTTON",L"Прибрати фото",BS_PUSHBUTTON,clearId);}else if(f.kind==L"lookup")f.edit=dyn(WC_COMBOBOXW,L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP);else if(f.kind==L"bool")f.edit=dyn(L"BUTTON",L"Так",BS_AUTOCHECKBOX|WS_TABSTOP);else{f.edit=dyn(L"EDIT",L"",WS_TABSTOP|(f.kind==L"memo"?ES_MULTILINE|ES_AUTOVSCROLL|WS_VSCROLL:ES_AUTOHSCROLL),0,WS_EX_CLIENTEDGE);if(f.limit)SendMessageW(f.edit,EM_SETLIMITTEXT,f.limit,0);if(f.kind==L"date")SendMessageW(f.edit,EM_SETCUEBANNER,TRUE,(LPARAM)L"ДД.ММ.РРРР (або порожньо)");}}
        refreshFields();layout();load();}
    V input(const Field& f){if(f.kind==L"photo")return blob(photo);if(f.kind==L"bool")return V::boolean(SendMessageW(f.edit,BM_GETCHECK,0,0)==BST_CHECKED);if(f.kind==L"lookup"){int n=(int)SendMessageW(f.edit,CB_GETCURSEL,0,0);if(n<0||n>=(int)f.options.size())throw L"Оберіть: "+f.label;return V(f.options[n].first);}wstring s=text(f.edit);if(f.kind==L"date")return parseDate(s);if(f.kind==L"int"){wchar_t* end;errno=0;long n=wcstol(s.c_str(),&end,10);if(s.empty()||*end||end==s.c_str()||errno==ERANGE)throw L"Введіть ціле число: "+f.label;return V(n);}if(f.kind==L"double"){std::replace(s.begin(),s.end(),L',',L'.');wchar_t* end;double n=wcstod(s.c_str(),&end);if(s.empty()||*end||end==s.c_str()||!std::isfinite(n))throw L"Введіть число: "+f.label;return V(n);}return s.empty()?V::null():V(s);}
    void save(bool add){if(inserting)add=true;if(!add&&selected<0)throw wstring(L"Оберіть запис для редагування");vector<V> values;for(auto& f:p().fields)values.push_back(input(f));long id=add?0:rows[selected][0].integer();db.save(p(),add,id,values);inserting=false;load();SetWindowTextW(navStatus,L"Зміни збережено");}
    void choose(){wchar_t path[MAX_PATH]{};OPENFILENAMEW of{};of.lStructSize=sizeof(of);of.hwndOwner=w;of.lpstrFile=path;of.nMaxFile=MAX_PATH;of.lpstrFilter=L"Зображення\0*.jpg;*.jpeg;*.png;*.bmp\0Усі файли\0*.*\0";of.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;if(!GetOpenFileNameW(&of))return;HANDLE h=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);if(h==INVALID_HANDLE_VALUE)throw wstring(L"Не вдалося відкрити фото");DWORD size=GetFileSize(h,nullptr);if(!size||size>5*1024*1024){CloseHandle(h);throw wstring(L"Розмір фото має бути від 1 байта до 5 МБ");}vector<BYTE> b(size);DWORD got;BOOL ok=ReadFile(h,b.data(),size,&got,nullptr);CloseHandle(h);if(!ok||got!=size)throw wstring(L"Не вдалося прочитати фото");setPhoto(std::move(b));}
    void drawPhoto(DRAWITEMSTRUCT* d){FillRect(d->hDC,&d->rcItem,(HBRUSH)(COLOR_WINDOW+1));if(photo.empty()){RECT r=d->rcItem;DrawTextW(d->hDC,L"Немає фото",-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);return;}HGLOBAL mem=GlobalAlloc(GMEM_MOVEABLE,photo.size());if(!mem)return;void* data=GlobalLock(mem);if(!data){GlobalFree(mem);return;}memcpy(data,photo.data(),photo.size());GlobalUnlock(mem);IStream* stream=nullptr;if(FAILED(CreateStreamOnHGlobal(mem,TRUE,&stream))){GlobalFree(mem);return;}{Gdiplus::Image image(stream);if(image.GetLastStatus()==Gdiplus::Ok&&image.GetWidth()&&image.GetHeight()){int w=d->rcItem.right-d->rcItem.left,h=d->rcItem.bottom-d->rcItem.top;double s=std::min((double)w/image.GetWidth(),(double)h/image.GetHeight());int iw=(int)(image.GetWidth()*s),ih=(int)(image.GetHeight()*s);Gdiplus::Graphics g(d->hDC);g.DrawImage(&image,d->rcItem.left+(w-iw)/2,d->rcItem.top+(h-ih)/2,iw,ih);}}stream->Release();}
    void layout(){if(!grid||tools.size()<7||nav.size()<4||!status)return;RECT r;GetClientRect(w,&r);int W=r.right,H=r.bottom;place(head,16,10,W-32,32);place(combo,16,48,W-220,220);place(sqlButton,W-194,48,178,30);
        place(fieldPick,16,86,260,220);place(tools[0],284,86,128,30);place(tools[1],420,86,128,30);place(tools[2],556,86,180,30);place(tools[3],744,86,W-760,30);
        place(opPick,16,124,170,220);place(criterion,194,124,W-550,29);place(tools[4],W-348,124,105,30);place(tools[5],W-235,124,100,30);place(tools[6],W-127,124,111,30);
        int gh=std::max(105,H/4-26);place(grid,16,163,W-32,gh);int y=175+gh;int bottom=H-93;
        for(size_t i=0;i<p().fields.size()&&i<labels.size();++i){auto& f=p().fields[i];place(labels[i],20,y+4,205,26);int height=25;if(f.kind==L"memo")height=std::max(36,bottom-y-6);if(f.kind==L"photo"){height=std::max(45,std::min(115,bottom-y-5));place(picture,225,y,150,height);place(GetDlgItem(w,chooseId),387,y,155,30);place(GetDlgItem(w,clearId),550,y,135,30);}else place(f.edit,225,y,W-245,f.kind==L"lookup"?190:height);y+=height+7;}
        int x=16;for(auto b:nav){place(b,x,H-82,82,29);x+=89;}place(GetDlgItem(w,174),x,H-82,165,29);x+=172;place(navStatus,x+6,H-78,W-x-22,25);
        x=16;for(auto b:buttons){int id=GetDlgCtrlID(b);int bw=id==104?150:id==108?105:98;place(b,x,H-44,bw,32);x+=bw+6;}place(status,x+8,H-39,W-x-20,28);}
    void init(){font=CreateFontW(-16,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,0,0,L"Segoe UI");titleFont=CreateFontW(-22,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,0,0,L"Segoe UI");head=control(L"STATIC",L"Доступ до бази даних | Практичне №14 | ІК-52 | C++ / ADO",SS_LEFT);SendMessageW(head,WM_SETFONT,(WPARAM)titleFont,TRUE);
        combo=control(WC_COMBOBOXW,L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,101);for(auto& p:pages)SendMessageW(combo,CB_ADDSTRING,0,(LPARAM)p.label.c_str());SendMessageW(combo,CB_SETCURSEL,0,0);sqlButton=control(L"BUTTON",L"SQL / Зв'язки",BS_PUSHBUTTON,150);
        fieldPick=control(WC_COMBOBOXW,L"",CBS_DROPDOWNLIST|WS_VSCROLL,151);opPick=control(WC_COMBOBOXW,L"",CBS_DROPDOWNLIST|WS_VSCROLL,152);for(auto t:{L"Точний збіг",L"Починається з",L"Містить",L"Більше / рівне",L"Менше / рівне",L"Діапазон ;"})SendMessageW(opPick,CB_ADDSTRING,0,(LPARAM)t);SendMessageW(opPick,CB_SETCURSEL,0,0);criterion=control(L"EDIT",L"",ES_AUTOHSCROLL|WS_TABSTOP,153,WS_EX_CLIENTEDGE);SendMessageW(criterion,EM_SETCUEBANNER,TRUE,(LPARAM)L"Значення (для діапазону: від;до)");
        const wchar_t* tn[]={L"Сортувати ↑",L"Сортувати ↓",L"Скинути сортування",L"Поля / підстановки",L"Фільтр",L"Пошук",L"Усі записи"};for(int i=0;i<7;++i)tools.push_back(control(L"BUTTON",tn[i],BS_PUSHBUTTON,160+i));
        grid=control(WC_LISTVIEWW,L"",LVS_REPORT|LVS_SINGLESEL|LVS_SHOWSELALWAYS|WS_TABSTOP,102,WS_EX_CLIENTEDGE);ListView_SetExtendedListViewStyle(grid,LVS_EX_FULLROWSELECT|LVS_EX_GRIDLINES);
        int ids[]={103,105,104,106,108,107};const wchar_t* names[]={L"Новий запис",L"Додати",L"Зберегти зміни",L"Видалити",L"Скасувати",L"Оновити"};for(int i=0;i<6;i++)buttons.push_back(control(L"BUTTON",names[i],BS_PUSHBUTTON|WS_TABSTOP,ids[i]));
        const wchar_t* nn[]={L"|< Перший",L"< Назад",L"Далі >",L"Кінець >|"};for(int i=0;i<4;++i)nav.push_back(control(L"BUTTON",nn[i],BS_PUSHBUTTON,170+i));control(L"BUTTON",L"Пов’язані записи",BS_PUSHBUTTON,174);navStatus=control(L"STATIC",L"",SS_LEFT);status=control(L"STATIC",L"",SS_LEFT);switchPage(0);}
    void fieldInfo(){wstring msg=L"Таблиця: "+p().table+L"\r\nПервинний ключ: "+p().key+L"\r\n\r\n";for(auto& f:p().fields){wstring kind=f.kind==L"text"?L"Текст":f.kind==L"memo"?L"Довгий текст":f.kind==L"date"?L"Дата (ДД.ММ.РРРР)":f.kind==L"int"?L"Ціле число":f.kind==L"double"?L"Дійсне число":f.kind==L"bool"?L"Так/Ні (типово Ні)":f.kind==L"photo"?L"Двійкове поле":L"Підстановка";msg+=f.label+L" — "+kind;if(f.limit)msg+=L" (до "+std::to_wstring(f.limit)+L" символів)";if(f.kind==L"lookup")msg+=L" → "+f.source+L" / "+f.key+L" / "+f.display;msg+=L"\r\n";}MessageBoxW(w,msg.c_str(),L"Метадані полів (аналог редактора полів)",MB_OK|MB_ICONINFORMATION);}

public:
    explicit App(const wstring& path):db(path){}
    ~App(){if(font)DeleteObject(font);if(titleFont)DeleteObject(titleFont);}
    static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM wp,LPARAM lp){App* a=(App*)GetWindowLongPtrW(h,GWLP_USERDATA);if(m==WM_NCCREATE){a=(App*)((CREATESTRUCTW*)lp)->lpCreateParams;a->w=h;SetWindowLongPtrW(h,GWLP_USERDATA,(LONG_PTR)a);}if(!a)return DefWindowProcW(h,m,wp,lp);try{switch(m){case WM_CREATE:a->init();return 0;case WM_SIZE:a->layout();return 0;case WM_GETMINMAXINFO:((MINMAXINFO*)lp)->ptMinTrackSize={1020,770};return 0;case WM_DRAWITEM:if(wp==203){a->drawPhoto((DRAWITEMSTRUCT*)lp);return TRUE;}break;case WM_NOTIFY:if(!a->loading&&((NMHDR*)lp)->idFrom==102&&((NMHDR*)lp)->code==LVN_ITEMCHANGED){auto n=(NMLISTVIEW*)lp;if((n->uNewState&LVIS_SELECTED)&&!(n->uOldState&LVIS_SELECTED))a->select(n->iItem);}return 0;case WM_COMMAND:{int id=LOWORD(wp);if(id==101&&HIWORD(wp)==CBN_SELCHANGE){a->switchPage((int)SendMessageW(a->combo,CB_GETCURSEL,0,0));return 0;}if(HIWORD(wp)!=BN_CLICKED)return 0;switch(id){case 103:a->newRecord();break;case 104:a->save(false);break;case 105:a->save(true);break;case 106:if(a->selected>=0&&MessageBoxW(h,L"Видалити вибраний запис?",L"Підтвердження",MB_YESNO|MB_ICONQUESTION)==IDYES){a->db.remove(a->p(),a->rows[a->selected][0].integer());a->load();}break;case 107:a->load();break;case 108:a->cancelEdit();break;case 150:{QueryWindow qw(a->db);qw.show(h);break;}case 160:a->sort(false);break;case 161:a->sort(true);break;case 162:a->sortSql.clear();a->load();break;case 163:a->fieldInfo();break;case 164:a->filter();break;case 165:a->findRecord();break;case 166:a->filterSql.clear();a->load();break;case 170:case 171:case 172:case 173:a->navigate(id-170);break;case 174:a->related();break;case 201:a->choose();break;case 202:a->setPhoto({});break;}return 0;}case WM_DESTROY:PostQuitMessage(0);return 0;}}catch(const wstring& e){a->error(e);if(m==WM_CREATE)return -1;}catch(...){a->error(L"Неочікувана помилка");if(m==WM_CREATE)return -1;}return DefWindowProcW(h,m,wp,lp);}
    int run(HINSTANCE instance){WNDCLASSW cls{};cls.lpfnWndProc=proc;cls.hInstance=instance;cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);cls.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);cls.lpszClassName=L"Lab14CppWindow";RegisterClassW(&cls);HWND h=CreateWindowExW(0,cls.lpszClassName,L"Практичне заняття №14. ЗМ2. ЛЗ15 — C++ / ADO",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1170,810,nullptr,nullptr,instance,this);if(!h)return 1;ShowWindow(h,SW_SHOWMAXIMIZED);UpdateWindow(h);MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}return 0;}
};
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,LPWSTR,int){HRESULT hr=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);if(FAILED(hr))return 1;INITCOMMONCONTROLSEX cc{sizeof(cc),ICC_LISTVIEW_CLASSES|ICC_STANDARD_CLASSES};InitCommonControlsEx(&cc);Gdiplus::GdiplusStartupInput gi;ULONG_PTR token=0;Gdiplus::GdiplusStartup(&token,&gi,nullptr);int result=1;try{wchar_t path[32768];GetModuleFileNameW(nullptr,path,32768);wstring dbpath=path;dbpath=dbpath.substr(0,dbpath.find_last_of(L"\\/")+1)+L"Students.mdb";if(GetFileAttributesW(dbpath.c_str())==INVALID_FILE_ATTRIBUTES)throw wstring(L"Покладіть Lab14.exe поруч із Students.mdb у папку Lab13.");App app(dbpath);result=app.run(inst);}catch(const wstring& e){MessageBoxW(nullptr,e.c_str(),L"Помилка запуску",MB_OK|MB_ICONERROR);}catch(...){MessageBoxW(nullptr,L"Неочікувана помилка запуску",L"Помилка",MB_OK|MB_ICONERROR);}if(token)Gdiplus::GdiplusShutdown(token);CoUninitialize();return result;}
