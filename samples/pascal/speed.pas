{ run: pascal speed.pas; time speed }
program Speed;
{ 速さの測定。langs.c、speed.b09、Speed.mod と同じ計算 }
type matrix = array[1..256, 1..256] of real;
var flag: array[1..1000000] of boolean;
    a, b, c: matrix;
    i, j, k, n, count: integer;
    s, x: real;

function Fib(n: integer): integer;
begin
  if n < 2 then Fib := n else Fib := Fib(n - 1) + Fib(n - 2)
end;

begin
  writeln('Pascal');
  writeln('fib(38)');  writeln(Fib(38));
  writeln('sieve x20');
  for k := 1 to 20 do begin
    FillChar(flag, SizeOf(flag), true);  count := 0;
    for i := 2 to 1000000 do
      if flag[i] then begin
        count := count + 1;  j := i + i;
        while j <= 1000000 do begin flag[j] := false; j := j + i end
      end
  end;
  writeln(count);
  writeln('matrix 256 x5');
  for i := 1 to 256 do for j := 1 to 256 do begin a[i, j] := i + j; b[i, j] := i - j end;
  for n := 1 to 5 do begin
    FillChar(c, SizeOf(c), 0);
    for i := 1 to 256 do for k := 1 to 256 do begin
      x := a[i, k];
      for j := 1 to 256 do c[i, j] := c[i, j] + x * b[k, j]
    end
  end;
  writeln(c[4, 6]:0:0);
  writeln('loop 100M');
  s := 0;
  for i := 1 to 100000000 do s := s + 1 / (i * 1.0 * i);
  writeln(sqrt(s * 6):0:8)
end.
