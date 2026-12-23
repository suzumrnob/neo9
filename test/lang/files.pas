program files;
type rec=record n:integer; nm:string[10]; v:real end;
var f:text; g:file of rec; h:file; r:rec; s:string[80]; i,j,k:integer; c:char; x:real; b:array[1..256] of byte; ip:^integer; q:file of integer; ok:boolean; arr:array[1..3] of ^rec; m0:integer; hp:^integer;
begin
 assign(f,'A:TEST.TXT'); rewrite(f); for i:=1 to 40 do writeln(f,'Line ',i:3,' ',i*1.5:6:2); write(f,'last'); close(f);
 reset(f); k:=0; while not eof(f) do begin readln(f,s); k:=k+1; if k in [1,20,40,41] then writeln(s,'|') end; close(f); writeln(k);
 assign(f,'a:num.dat'); rewrite(f); writeln(f,'12 -7 3.25'); writeln(f); writeln(f,'  99 abc'); close(f); reset(f); read(f,i,j,x); writeln(i,j:4,x:6:2,eoln(f)); read(f,k); write(k); while not eoln(f) do begin read(f,c); write('<',c,'>') end; readln(f); writeln(eof(f)); close(f);
 assign(g,'A:R.DAT'); rewrite(g); for i:=0 to 9 do begin r.n:=i; r.nm:='rec'+chr(48+i); r.v:=i/4; write(g,r) end; writeln(filesize(g),filepos(g):3); seek(g,3); read(g,r); writeln(r.n,r.nm,r.v:6:2); seek(g,3); r.nm:='changed'; write(g,r); close(g);
 reset(g); writeln(filesize(g)); while not eof(g) do begin read(g,r); write(r.nm,' ') end; writeln; seek(g,filesize(g)); r.n:=77; write(g,r); close(g); reset(g); seek(g,10); read(g,r); writeln(r.n,filesize(g):4); close(g);
 {$I-} assign(f,'A:NOFILE.X'); reset(f); i:=ioresult; writeln('io ',i,' ',ioresult); seek(g,50); writeln(ioresult); assign(g,'A:R.DAT'); reset(g); seek(g,50); writeln(ioresult); close(g); {$I+}
 for i:=1 to 256 do b[i]:=i and 255; assign(h,'A:BLK.BIN'); rewrite(h); blockwrite(h,b,2); blockwrite(h,b,1); close(h); fillchar(b,256,0); reset(h); writeln(filesize(h)); blockread(h,b,2,i); writeln(i,b[1]:4,b[200]:4); blockread(h,b,2,i); writeln(i,eof(h):6); close(h);
 rename(h,'A:NEW.BIN'); reset(h); writeln(filesize(h)); close(h); erase(h); {$I-} reset(h); writeln(ioresult); {$I+}
 assign(q,'A:INTS'); rewrite(q); for i:=1 to 300 do write(q,i); seek(q,150); read(q,i); writeln(i,filesize(q):5); close(q);
 m0:=memavail; mark(hp); for i:=1 to 3 do new(arr[i]); arr[2]^.n:=5; dispose(arr[2]); new(arr[2]); writeln(arr[2]^.n); dispose(arr[1]); dispose(arr[3]); dispose(arr[2]); writeln(m0=memavail,m0=maxavail); getmem(ip,1000); writeln(m0-memavail); release(hp); writeln(m0=memavail);
 write(lst,'printer'); writeln(con,'con'); writeln(paramcount,paramstr(1),paramstr(2));
 mem[$5000]:=65; writeln(chr(mem[$5000]),mem[addr(i)]=lo(i));  
 for i:=1 to 2000 do begin j:=random(10); if (j<0) or (j>9) then write('BAD'); x:=random; if (x<0) or (x>=1) then write('BADR') end; writeln('rnd');
end.
