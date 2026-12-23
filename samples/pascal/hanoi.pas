program Hanoi;
{ The disks move on the screen }
const n = 5;
var h: array[1..3] of integer;      { height of each tower }
    p: array[1..3, 1..n] of integer;
    i, moves: integer;

procedure Draw(t, level, size: integer; on: boolean);
var i: integer;
begin
  GotoXY(t * 24 - 12 - size, 20 - level);
  if on then begin
    TextColor(size + 1);
    for i := 1 to size * 2 + 1 do write('=')
  end else
    for i := 1 to size * 2 + 1 do write(' ');
end;

procedure Move1(a, b: integer);
var d: integer;
begin
  d := p[a, h[a]];
  Draw(a, h[a], d, false);
  h[a] := h[a] - 1;
  h[b] := h[b] + 1;
  p[b, h[b]] := d;
  Draw(b, h[b], d, true);
  moves := moves + 1;
  Delay(80)
end;

procedure Tower(k, a, b, c: integer);
begin
  if k > 0 then begin
    Tower(k - 1, a, c, b);
    Move1(a, b);
    Tower(k - 1, c, b, a)
  end
end;

begin
  ClrScr;
  for i := 1 to 3 do h[i] := 0;
  for i := n downto 1 do begin
    h[1] := h[1] + 1;  p[1, h[1]] := i;  Draw(1, h[1], i, true)
  end;
  moves := 0;
  Tower(n, 1, 3, 2);
  NormVideo;
  GotoXY(1, 22);  writeln(moves, ' moves')
end.
