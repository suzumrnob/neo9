program lang(output);
label 10,20;
const n=5; neg=-7; msg='const'; esc=^['x'#65^M; big=$7FFF; half=0.5;
  days:array[1..7] of string[3]=('Sun','Mon','Tue','Wed','Thu','Fri','Sat');
  tbl:array[0..2,0..2] of integer=((1,2,3),(4,5,6),(7,8,9));
  cnt:integer=100;
  dig:set of char=['0'..'9'];
type color=(red,green,blue,white); small=0..9; index=1..n;
  str20=string[20]; vec=array[index] of integer;
  pt=^node; node=record key:integer; name:string[8]; left,right:pt end;
  shape=record x,y:integer; case kind:color of red:(r:real); green:(w,h:integer); blue:(c:array[1..6] of char) end;
  p3=record a:byte; b:array[1..3] of record u,v:integer end end;
var i,j,k:integer; b:byte; ch:char; ok:boolean; r,s:real; col:color; v,w:vec; st,su:str20; root,p:pt; sh:shape; q:p3; cs:set of char; cl:set of color; m:array[1..3,1..4] of integer; sm:small; ff:array[boolean] of integer; ac:array[1..5] of char; long:string[255];
function fact(n:integer):real;
begin if n<=1 then fact:=1 else fact:=n*fact(n-1) end;
function fib(n:integer):integer;
begin if n<2 then fib:=n else fib:=fib(n-1)+fib(n-2) end;
procedure swp(var a,b:integer);
var t:integer; begin t:=a; a:=b; b:=t end;
procedure insert1(var t:pt;k:integer;nm:str20);
begin
  if t=nil then begin new(t); t^.key:=k; t^.name:=nm; t^.left:=nil; t^.right:=nil end
  else if k<t^.key then insert1(t^.left,k,nm) else insert1(t^.right,k,nm)
end;
procedure show(t:pt);
begin if t<>nil then begin show(t^.left); write(t^.key,':',t^.name,' '); show(t^.right) end end;
function odd2(n:integer):boolean; forward;
function even2(n:integer):boolean;
begin if n=0 then even2:=true else even2:=odd2(n-1) end;
function odd2;
begin if n=0 then odd2:=false else odd2:=even2(n-1) end;
procedure outer(a:integer);
var x,y:integer;
  procedure inner(d:integer);
  begin x:=x+a*d; if d>0 then inner(d-1); y:=y+1 end;
begin x:=0; y:=0; inner(4); write(x,' ',y,' ') end;
procedure recn(d:integer);
var loc:array[1..3] of integer; z:integer;
  procedure add(k:integer); begin loc[k]:=loc[k]+d; z:=z+loc[k] end;
begin
  for z:=1 to 3 do loc[z]:=z; z:=0;
  if d>0 then recn(d-1);
  add(1); add(3); write(d,'=',z,' ')
end;
function join(a,b:str20;c:char):str20;
begin join:=a+c+b end;
function sumv(v:vec):integer;
var i,s:integer; begin s:=0; for i:=1 to n do begin s:=s+v[i]; v[i]:=0 end; sumv:=s end;
procedure chg(var s:str20;v:vec);
begin s:='<'+s+'>'; v[1]:=99 end;
begin
  writeln(msg,n:3,neg:4,big:7,length(esc):2,half:5:2);
  writeln(7 div 2,-7 div 2:4,7 mod 3:3,-7 mod 3:4,7 and 3:3,8 or 1:3,5 xor 1:3,not 0:4,1 shl 10:6,-1 shr 12:4);
  i:=300; b:=lo(i); writeln(b,hi(i):3,swap(i):7,b+250:5);
  i:=32767; i:=i+1; writeln(i);
  writeln(17/4:8:3,2*3.5:6:1,1e3:9:1,-2.75:7:2,3:4,abs(-5):3,abs(-2.5):5:1,sqr(12):5,sqr(1.5):6:2);
  for i:=1 to 7 do write(days[i],' '); writeln;
  k:=0; for i:=0 to 2 do for j:=0 to 2 do k:=k+tbl[i,j]*(i+1); writeln(k,cnt:5); cnt:=cnt+1; writeln(cnt);
  for i:=1 to n do v[i]:=i*i; w:=v; v[2]:=0; for i:=n downto 1 do write(w[i],' '); writeln(sumv(w),' ',w[3]);
  i:=3; j:=8; swp(i,j); writeln(i,j:3); swp(v[1],v[5]); writeln(v[1],v[5]:4);
  for i:=1 to 3 do for j:=1 to 4 do m[i,j]:=i*10+j; writeln(m[2,3],m[3][4]:4);
  writeln(fact(10):10:0,fib(15):5,' ',even2(10),odd2(7));
  root:=nil; insert1(root,5,'five'); insert1(root,2,'two'); insert1(root,8,'eight'); insert1(root,3,'three'); insert1(root,9,'nine'); show(root); writeln;
  outer(3); recn(3); writeln;
  for col:=red to white do write(ord(col)); write(' ',ord(succ(red)),ord(pred(white))); cl:=[red,blue]; writeln(' ',red in cl,green in cl,cl*[blue,white]=[blue],cl+[green]>=[green,blue]);
  sh.x:=1; sh.y:=2; sh.kind:=green; with sh do begin w:=30; h:=w+x+y; writeln(w,h:4) end; sh.kind:=red; sh.r:=1.25; writeln(sh.r:5:2);
  for i:=1 to 3 do with q.b[i] do begin u:=i; v:=i*i end; q.a:=7; with q,b[2] do writeln(a,u:3,v:3);
  st:='Pascal'; su:=join(st,'CP/M','-'); writeln(su,length(su):4); chg(su,v); writeln(su,v[1]:4);
  writeln(copy(su,2,3),pos('CP',su):3,pos('zz',su):2,concat('a','bc',st),'|',copy(su,10,99),'|');
  delete(su,1,2); insert('INS',su,3); writeln(su); su[1]:='X'; writeln(su[1],su[2],ord(su[0]):4);
  writeln('abc'<'abd',' ','abc'<'ab',' ',st='Pascal',' ',st<>'pascal',' ','b'>'abc',' ',''<'a');
  str(12345,st); str(-3.14159:8:3,su); writeln(st,'|',su,'|'); val('  42',i,j); writeln(i,j:3); val('12x4',i,j); writeln(j); val('-3.5e2',r,j); writeln(r:8:2,j:3); val('$1F',i,j); writeln(i,j:2);
  cs:=['a'..'e','x']; ch:='c'; if ch in cs then write('in '); if not('q' in cs) then write('out '); if ch in dig then write('dig'); cs:=cs-['c']+[ch,'z']-['a'..'b']; for ch:='a' to 'z' do if ch in cs then write(ch); writeln;
  i:=7; case i of 1,2:write('low'); 3..6:write('mid'); 7,9:begin write('seven') end; else write('else') end;
  case 'k' of 'a'..'j':write('A'); 'k'..'z':write('K') end; case i*100 of 100:write('x') else write('E') end; writeln;
  i:=0; repeat i:=i+1; if i=3 then goto 10 until i>10; 10: write(i); 20: i:=i-1; if i>0 then goto 20; writeln(i);
  while (i<10) and (i*i<50) do i:=i+1; writeln(i);
  ff[false]:=1; ff[true]:=2; writeln(ff[3>2],ff[3<2]); ok:=(i>3) or false; writeln(ok,not ok,ok and (i=8),ok xor true);
  ac:='hello'; write(ac); ac[1]:='J'; st:=ac; writeln(st,ac='Jello'); st:=ac+'!'; writeln(st);
  writeln(trunc(-3.7),round(3.5):3,round(-3.5):4,trunc(1e4):6,int(-3.7):6:1,frac(3.25):6:2,ord('A'):4,chr(66),upcase('q'),odd(3));
  p:=root; while p^.right<>nil do p:=p^.right; writeln(p^.key); long:=''; for i:=1 to 300 do long:=long+'x'; writeln(length(long)); 
  r:=0; for i:=1 to 100 do r:=r+1/i; writeln(r:12:8); sm:=9; sm:=pred(sm); writeln(sm); for i:=5 to 4 do write('no'); for i:=255 to 257 do write(i,' '); for b:=250 to 255 do write(b,' '); writeln;
  s:=1; i:=0; while s>1e-10 do begin s:=s/2; i:=i+1 end; writeln(i); writeln(-5 mod 3,' ',(-5) div 3,' ',maxint); r:=i; writeln(r:6:1,r>33,r=34,i<34.5); writeln(sizeof(sh)>0,sizeof(integer),sizeof(str20))
end.
