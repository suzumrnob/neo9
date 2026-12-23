program Primes;
const max = 2000;
var flag: array[2..max] of boolean;
    i, k, count: integer;
    last: set of 0..9;
begin
  FillChar(flag, SizeOf(flag), true);
  count := 0;  last := [];
  for i := 2 to max do
    if flag[i] then begin
      count := count + 1;
      last := last + [i mod 10];
      write(i:6);
      if i < 45 then begin
        k := i * i;
        while k <= max do begin flag[k] := false; k := k + i end
      end
    end;
  writeln;  writeln(count, ' primes');
  write('Last digits: ');
  for i := 0 to 9 do if i in last then write(i, ' ');
  writeln
end.
