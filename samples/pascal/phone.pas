program Phone;
{ A file of records: add, list, find }
type
  entry = record name: string[20]; tel: string[14] end;
var
  f: file of entry;  e: entry;  c: char;  s: string[20];  i, n: integer;
begin
  Assign(f, 'PHONE.DAT');
  {$I-} Reset(f) {$I+};
  if IOresult <> 0 then Rewrite(f);
  repeat
    writeln;  write(FileSize(f), ' entries.  A)dd  L)ist  F)ind  Q)uit > ');
    read(Kbd, c);  c := UpCase(c);  writeln(c);
    case c of
      'A': begin
             write('Name: ');  readln(e.name);
             write('Tel:  ');  readln(e.tel);
             Seek(f, FileSize(f));  write(f, e)
           end;
      'L', 'F': begin
             s := '';
             if c = 'F' then begin write('Part of the name: '); readln(s) end;
             Seek(f, 0);  n := 0;
             while not Eof(f) do begin
               read(f, e);
               if (s = '') or (Pos(s, e.name) > 0) then begin
                 write(e.name);
                 for i := Length(e.name) to 22 do write('.');
                 writeln(' ', e.tel);  n := n + 1
               end
             end;
             if n = 0 then writeln('Nothing found.')
           end
    end
  until c = 'Q';
  Close(f)
end.
