MODULE Hello;
FROM InOut IMPORT WriteString, WriteInt, WriteLn;
VAR i: INTEGER;
BEGIN
  WriteString("Hello from Modula-2 on OS-9!"); WriteLn;
  FOR i := 1 TO 10 DO
    WriteInt(i * i, 5)
  END;
  WriteLn
END Hello.
