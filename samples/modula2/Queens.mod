MODULE Queens;
FROM InOut IMPORT Write, WriteString, WriteCard, WriteLn;
TYPE Row = [1..8];
VAR a: ARRAY Row OF BOOLEAN; b: ARRAY [2..16] OF BOOLEAN; c: ARRAY [-7..7] OF BOOLEAN;
    x: ARRAY Row OF Row; count: CARDINAL; i, j: INTEGER;

PROCEDURE Print;
VAR r, k: Row;
BEGIN
  FOR r := 1 TO 8 DO
    FOR k := 1 TO 8 DO
      IF x[k] = r THEN WriteString(" Q") ELSE WriteString(" .") END
    END;
    WriteLn
  END
END Print;

PROCEDURE Try(i: INTEGER);
VAR j: INTEGER;
BEGIN
  FOR j := 1 TO 8 DO
    IF a[j] & b[i+j] & c[i-j] THEN
      x[i] := j; a[j] := FALSE; b[i+j] := FALSE; c[i-j] := FALSE;
      IF i < 8 THEN Try(i + 1)
      ELSE INC(count); IF count = 1 THEN Print END
      END;
      a[j] := TRUE; b[i+j] := TRUE; c[i-j] := TRUE
    END
  END
END Try;

BEGIN
  FOR i := 1 TO 8 DO a[i] := TRUE END;
  FOR i := 2 TO 16 DO b[i] := TRUE END;
  FOR i := -7 TO 7 DO c[i] := TRUE END;
  count := 0;
  Try(1);
  WriteCard(count, 1); WriteString(" solutions"); WriteLn
END Queens.
