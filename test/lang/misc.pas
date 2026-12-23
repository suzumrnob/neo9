program misc;
type s8=string[8]; big=record a:array[1..20] of integer; s:s8 end; e=(one,two,three);
var i:integer; g:big; x:real; w:array[1..3] of e; st:set of 10..90; ss:set of e; t:s8; abs1:byte absolute i; b2:integer absolute $6000; fl:boolean;
const tab:record n:s8; v:array[1..2] of real end=(n:'tab';v:(1.5,-2)); ee:e=two; pts:array[1..2] of record x,y:integer end=((x:1;y:2),(x:3;y:4));
function rec(n:integer; b:big; s:s8; r:real; c:char; var tot:real; z:e):s8;
var loc:big; st:s8;
begin
 loc:=b; loc.a[n+1]:=n*n; tot:=tot+r*n; st:=s+c;
 if n>0 then rec:=rec(n-1,loc,st,r+0.5,succ(c),tot,pred(three)) else begin for n:=1 to 5 do write(loc.a[n],' '); write(st,' ',ord(z),' '); rec:=st+'!' end;
 if loc.a[n+1]<>n*n then write('');
end;
procedure p1(var u;n:integer); var a:array[1..100] of byte absolute u; begin for n:=1 to n do a[n]:=n end;
function f3:integer; begin f3:=i*2 end;
function rr(x:real):real; begin if x>10 then rr:=x else rr:=rr(x*2)+1 end;
procedure ex(n:integer); begin if n>2 then begin write('exit '); exit end; write('noexit ') end;
begin
 fillchar(g,sizeof(g),0); x:=0; t:=rec(4,g,'ab',1.0,'k',x,one); writeln(t,x:8:2,g.a[1]:3);
 p1(g.a,4); writeln(g.a[1]:6,g.a[2]:6); i:=$1234; writeln(abs1); b2:=77; writeln(mem[$6000]); writeln(tab.n,tab.v[1]:5:1,tab.v[2]:5:1,ord(ee),pts[2].x,pts[1].y);
 st:=[10,20..30,90]; i:=25; writeln(i in st,40 in st,i+65 in st,st*[20..22]=[20,21,22],sizeof(st)); ss:=[one]; ss:=ss+[three]; writeln(two in ss,three in ss);
 writeln(f3,rr(1.5):8:2); ex(1); ex(3); writeln; for w[1]:=one to three do ; 
 writeln(1.0,' ',-1e-5,' ',0.0,' ',12345.678:12,' ',1e20:10,' ',0.05:4:1,0.95:5:1,999.999:8:2,-0.001:7:2,1/3:3:9);
 write('a':3,'bc':1,true:6,12:1,^G); writeln; fl:=x>1; if fl and (x<100) then writeln('ok'); writeln(random(1),trunc(int(5.5)),swap($1234),lo($1234),hi($1234));
 t:='12345678xx'; writeln(t,length(t)); t:=copy(t,3,100); writeln(t); insert('zzz',t,20); writeln(t); insert('AB',t,1); writeln(t); delete(t,3,100); writeln(t);
 with g do with pts[1] do begin a[2]:=x; s:='w' end; writeln(g.a[2],g.s); i:=0; while true do begin i:=i+1; if i>5 then begin writeln('done'); halt end end
end.
