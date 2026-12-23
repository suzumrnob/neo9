(* 3 つの部分からできている。Stacks と Calc は別々の OS-9 モジュールになり、
   実行を始めるときに、名前でさがしてつながれる (動的リンク)。
   Calc は、逆ポーランド記法の電卓。空の行で終わり *)

DEFINITION MODULE Stacks;
  TYPE Stack;                          (* 中身は外から見えない *)
  PROCEDURE Create(VAR s: Stack);
  PROCEDURE Push(VAR s: Stack; x: INTEGER);
  PROCEDURE Pop(VAR s: Stack): INTEGER;
  PROCEDURE Empty(s: Stack): BOOLEAN;
END Stacks.

IMPLEMENTATION MODULE Stacks;
  FROM Storage IMPORT ALLOCATE, DEALLOCATE;
  TYPE Stack = POINTER TO Cell;
       Cell = RECORD value: INTEGER; next: Stack END;

  PROCEDURE Create(VAR s: Stack);
  BEGIN s := NIL END Create;

  PROCEDURE Push(VAR s: Stack; x: INTEGER);
  VAR c: Stack;
  BEGIN
    NEW(c); c^.value := x; c^.next := s; s := c
  END Push;

  PROCEDURE Pop(VAR s: Stack): INTEGER;
  VAR c: Stack; x: INTEGER;
  BEGIN
    IF s = NIL THEN RETURN 0 END;
    c := s; x := c^.value; s := c^.next; DISPOSE(c);
    RETURN x
  END Pop;

  PROCEDURE Empty(s: Stack): BOOLEAN;
  BEGIN RETURN s = NIL END Empty;
END Stacks.

MODULE Calc;
  FROM InOut IMPORT ReadLine, WriteString, WriteInt, WriteLn;
  IMPORT Stacks;
  VAR line: ARRAY [0..79] OF CHAR; i: CARDINAL; n: INTEGER; s: Stacks.Stack; ch: CHAR;
BEGIN
  WriteString("Reverse Polish calculator.  Example: 3 4 + 5 *"); WriteLn;
  Stacks.Create(s);
  LOOP
    WriteString("> "); ReadLine(line);
    IF line[0] = 0C THEN EXIT END;
    i := 0;
    WHILE (i <= HIGH(line)) & (line[i] # 0C) DO
      ch := line[i];
      CASE ch OF
        "0".."9":
          n := 0;
          WHILE (line[i] >= "0") & (line[i] <= "9") DO
            n := n * 10 + INTEGER(ORD(line[i]) - ORD("0")); INC(i)
          END;
          DEC(i); Stacks.Push(s, n)
      | "+": Stacks.Push(s, Stacks.Pop(s) + Stacks.Pop(s))
      | "*": Stacks.Push(s, Stacks.Pop(s) * Stacks.Pop(s))
      | "-": n := Stacks.Pop(s); Stacks.Push(s, Stacks.Pop(s) - n)
      | "/": n := Stacks.Pop(s); Stacks.Push(s, Stacks.Pop(s) DIV n)
      ELSE (* 空白など *)
      END;
      INC(i)
    END;
    WHILE NOT Stacks.Empty(s) DO WriteInt(Stacks.Pop(s), 8) END; WriteLn
  END
END Calc.
