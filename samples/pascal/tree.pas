program Tree;
{ Sort words with a binary tree on the heap }
type
  link = ^node;
  str12 = string[12];
  node = record
    word: str12;  count: integer;
    left, right: link
  end;
const n = 16;
  list: array[1..n] of str12 = ('pascal', 'begin', 'end', 'while', 'repeat',
    'pascal', 'until', 'record', 'pointer', 'begin', 'case', 'heap',
    'set', 'string', 'begin', 'file');
var root: link;  i, before: integer;

procedure Enter(var t: link; w: str12);
begin
  if t = nil then begin
    New(t);
    with t^ do begin word := w; count := 1; left := nil; right := nil end
  end
  else if w < t^.word then Enter(t^.left, w)
  else if w > t^.word then Enter(t^.right, w)
  else t^.count := t^.count + 1
end;

procedure Show(t: link; depth: integer);
begin
  if t <> nil then begin
    Show(t^.left, depth + 1);
    writeln(' ':depth * 4, t^.word, ' (', t^.count, ')');
    Show(t^.right, depth + 1)
  end
end;

begin
  root := nil;  before := MemAvail;
  for i := 1 to n do Enter(root, list[i]);
  Show(root, 0);
  writeln(SizeOf(node), ' bytes each, ', before - MemAvail, ' bytes used')
end.
