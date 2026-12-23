IMPLEMENTATION MODULE Strings;

PROCEDURE Length(s: ARRAY OF CHAR): CARDINAL;
VAR i: CARDINAL;
BEGIN
  i := 0;
  WHILE (i <= HIGH(s)) & (s[i] # 0C) DO INC(i) END;
  RETURN i
END Length;

PROCEDURE Assign(s: ARRAY OF CHAR; VAR d: ARRAY OF CHAR);
BEGIN Copy(s, 0, HIGH(s) + 1, d) END Assign;

PROCEDURE Append(s: ARRAY OF CHAR; VAR d: ARRAY OF CHAR);
VAR i, j: CARDINAL;
BEGIN
  i := Length(d); j := 0;
  WHILE (i <= HIGH(d)) & (j <= HIGH(s)) & (s[j] # 0C) DO
    d[i] := s[j]; INC(i); INC(j)
  END;
  IF i <= HIGH(d) THEN d[i] := 0C END
END Append;

PROCEDURE Concat(a, b: ARRAY OF CHAR; VAR d: ARRAY OF CHAR);
BEGIN Assign(a, d); Append(b, d) END Concat;

PROCEDURE Copy(s: ARRAY OF CHAR; pos, len: CARDINAL; VAR d: ARRAY OF CHAR);
VAR i: CARDINAL;
BEGIN
  i := 0;
  WHILE (i < len) & (i <= HIGH(d)) & (pos <= HIGH(s)) & (s[pos] # 0C) DO
    d[i] := s[pos]; INC(i); INC(pos)
  END;
  IF i <= HIGH(d) THEN d[i] := 0C END
END Copy;

PROCEDURE Insert(s: ARRAY OF CHAR; VAR d: ARRAY OF CHAR; pos: CARDINAL);
VAR i, n, k: CARDINAL;
BEGIN
  n := Length(s); k := Length(d);
  IF pos > k THEN pos := k END;
  IF n = 0 THEN RETURN END;
  i := k + 1;
  WHILE i > pos DO
    DEC(i);
    IF i + n <= HIGH(d) THEN IF i < k THEN d[i + n] := d[i] ELSE d[i + n] := 0C END END
  END;
  i := 0;
  WHILE (i < n) & (pos + i <= HIGH(d)) DO d[pos + i] := s[i]; INC(i) END
END Insert;

PROCEDURE Delete(VAR d: ARRAY OF CHAR; pos, len: CARDINAL);
VAR k: CARDINAL;
BEGIN
  k := Length(d);
  IF pos >= k THEN RETURN END;
  IF len > k - pos THEN len := k - pos END;
  WHILE pos + len < k DO d[pos] := d[pos + len]; INC(pos) END;
  d[pos] := 0C
END Delete;

PROCEDURE Pos(sub, s: ARRAY OF CHAR): CARDINAL;
VAR i, j, n, m: CARDINAL;
BEGIN
  n := Length(s); m := Length(sub);
  IF m <= n THEN
    FOR i := 0 TO n - m DO
      j := 0;
      WHILE (j < m) & (s[i + j] = sub[j]) DO INC(j) END;
      IF j = m THEN RETURN i END
    END
  END;
  RETURN HIGH(s) + 1
END Pos;

PROCEDURE CompareStr(a, b: ARRAY OF CHAR): INTEGER;
BEGIN
  IF a = b THEN RETURN 0 ELSIF a < b THEN RETURN -1 ELSE RETURN 1 END
END CompareStr;

PROCEDURE CAPS(VAR s: ARRAY OF CHAR);
VAR i: CARDINAL;
BEGIN
  i := 0;
  WHILE (i <= HIGH(s)) & (s[i] # 0C) DO s[i] := CAP(s[i]); INC(i) END
END CAPS;

END Strings.
