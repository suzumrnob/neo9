(* run: m2 Words.mod; Words /h0/SYS/help *)
MODULE Words;
(* ファイルの言葉を数えて、辞書の順に並べる *)
FROM InOut IMPORT WriteString, WriteCard, WriteLn;
FROM Storage IMPORT ALLOCATE;
FROM Strings IMPORT CompareStr;
FROM OS9 IMPORT GetArg;
IMPORT FileSystem;
TYPE Name = ARRAY [0..11] OF CHAR;
     Tree = POINTER TO Node;
     Node = RECORD word: Name; count: CARDINAL; left, right: Tree END;
VAR root: Tree; f: FileSystem.File; ch: CHAR; w: Name; n, col: CARDINAL;
    path: ARRAY [0..39] OF CHAR;

PROCEDURE Enter(VAR t: Tree);
VAR r: INTEGER;
BEGIN
  IF t = NIL THEN
    NEW(t);
    WITH t^ DO word := w; count := 1; left := NIL; right := NIL END
  ELSE
    r := CompareStr(w, t^.word);
    IF r < 0 THEN Enter(t^.left) ELSIF r > 0 THEN Enter(t^.right)
    ELSE INC(t^.count) END
  END
END Enter;

PROCEDURE List(t: Tree);
BEGIN
  IF t # NIL THEN
    List(t^.left);
    IF t^.count > 1 THEN
      WriteCard(t^.count, 4); WriteString(" "); WriteString(t^.word);
      INC(col);
      IF col MOD 5 = 0 THEN WriteLn ELSE
        n := 0; WHILE (n < 12) & (t^.word[n] # 0C) DO INC(n) END;
        WHILE n < 11 DO WriteString(" "); INC(n) END
      END
    END;
    List(t^.right)
  END
END List;

BEGIN
  GetArg(1, path);
  FileSystem.Lookup(f, path, FALSE);
  IF f.res = FileSystem.notdone THEN WriteString("cannot open "); WriteString(path); WriteLn; HALT END;
  root := NIL; n := 0; col := 0;
  REPEAT
    FileSystem.ReadChar(f, ch); ch := CAP(ch);
    IF (ch >= "A") & (ch <= "Z") THEN
      IF n < 11 THEN w[n] := ch; INC(n) END
    ELSIF n > 0 THEN w[n] := 0C; Enter(root); n := 0
    END
  UNTIL f.eof;
  FileSystem.Close(f);
  List(root); WriteLn
END Words.
