(* run: m2 Talk.mod; Talk English; Talk Japanese; Talk French *)
(* Talk は、English も Japanese も IMPORT していない。
   打った名前の MODULE を、実行中に Loader で読み込み、手続き Greet をさがして呼ぶ。
   新しい部品を足しても、Talk はコンパイルし直さなくてよい *)

DEFINITION MODULE English;
  PROCEDURE Greet(n: INTEGER);
END English.

IMPLEMENTATION MODULE English;
  FROM InOut IMPORT WriteString, WriteLn;
  PROCEDURE Greet(n: INTEGER);
  BEGIN
    WHILE n > 0 DO WriteString("Good morning! "); DEC(n) END; WriteLn
  END Greet;
BEGIN
  WriteString("[English is ready] ")
END English.

DEFINITION MODULE Japanese;
  PROCEDURE Greet(n: INTEGER);
END Japanese.

IMPLEMENTATION MODULE Japanese;
  FROM InOut IMPORT WriteString, WriteLn;
  PROCEDURE Greet(n: INTEGER);
  BEGIN
    WHILE n > 0 DO WriteString("OHAYOU GOZAIMASU! "); DEC(n) END; WriteLn
  END Greet;
BEGIN
  WriteString("[Japanese is ready] ")
END Japanese.

MODULE Talk;
  FROM InOut IMPORT WriteString, WriteLn;
  FROM OS9 IMPORT GetArg;
  FROM Loader IMPORT Module, Load, Lookup;
  VAR name: ARRAY [0..29] OF CHAR; m: Module; ok: BOOLEAN;
      greet: PROCEDURE (INTEGER);
BEGIN
  GetArg(1, name);
  Load(name, m, ok);
  IF ok THEN Lookup(m, "Greet", greet, ok) END;
  IF ok THEN greet(2)
  ELSE WriteString("I do not know "); WriteString(name); WriteLn
  END
END Talk.
