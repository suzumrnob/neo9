program Snake;
{ Arrow keys (or E S D X) to turn, Q to stop }
const w = 40; h = 20; max = 200;
type cell = record x, y: integer end;
var b: array[0..max] of cell;
    head, len, dx, dy, x, y, fx, fy, score, i: integer;
    dead: boolean;  c: char;

function Hit(x, y: integer): boolean;
var i, k: integer;
begin
  Hit := false;  k := head;
  for i := 1 to len do begin
    if (b[k].x = x) and (b[k].y = y) then Hit := true;
    if k = 0 then k := max else k := k - 1
  end
end;

procedure Food;
begin
  repeat fx := Random(w - 2) + 2; fy := Random(h - 2) + 2 until not Hit(fx, fy);
  GotoXY(fx, fy);  TextColor(2);  write('*')
end;

begin
  ClrScr;  TextColor(1);
  for i := 1 to w do begin GotoXY(i, 1); write('#'); GotoXY(i, h); write('#') end;
  for i := 1 to h do begin GotoXY(1, i); write('#'); GotoXY(w, i); write('#') end;
  Randomize;
  x := 10; y := 10; dx := 1; dy := 0; len := 4; head := 3; score := 0; dead := false;
  for i := 0 to 3 do begin b[i].x := 7 + i; b[i].y := 10 end;
  Food;
  repeat
    if KeyPressed then begin
      read(Kbd, c);
      case UpCase(c) of
        ^E, 'E': if dy = 0 then begin dx := 0; dy := -1 end;
        ^X, 'X': if dy = 0 then begin dx := 0; dy := 1 end;
        ^S, 'S': if dx = 0 then begin dx := -1; dy := 0 end;
        ^D, 'D': if dx = 0 then begin dx := 1; dy := 0 end;
        'Q': dead := true
      end
    end;
    x := x + dx;  y := y + dy;
    if (x = 1) or (x = w) or (y = 1) or (y = h) or Hit(x, y) then dead := true
    else begin
      if (x = fx) and (y = fy) then begin
        len := len + 3;  score := score + 10;  write(^G);  Food
      end;
      i := head - len + 1;  if i < 0 then i := i + max + 1;
      if (b[i].x > 0) and ((b[i].x <> x) or (b[i].y <> y)) then begin
        GotoXY(b[i].x, b[i].y);  write(' ')
      end;
      head := (head + 1) mod (max + 1);
      b[head].x := x;  b[head].y := y;
      GotoXY(x, y);  TextColor(4);  write('O');
      TextColor(7);  GotoXY(w + 4, 3);  write('Score ', score);
      if dy = 0 then Delay(70) else Delay(120)
    end
  until dead or (len > max - 5);
  GotoXY(w + 4, 5);  write('Game over');
  GotoXY(1, h + 2)
end.
