MODULE Dyn;
FROM InOut IMPORT WriteString, WriteInt, WriteLn;
IMPORT Loader;
VAR m: Loader.Module; ok: BOOLEAN; area: PROCEDURE (INTEGER): INTEGER; bump: PROC;
BEGIN
  WriteString("start"); WriteLn;
  Loader.Load("Shapes", m, ok);
  IF ok THEN
    Loader.Lookup(m, "Area", area, ok); IF ok THEN WriteInt(area(5), 5) END;
    Loader.Lookup(m, "Bump", bump, ok); IF ok THEN bump; WriteInt(area(5), 5) END;
    Loader.Lookup(m, "count", area, ok); IF NOT ok THEN WriteString(" count is not a procedure") END
  END; WriteLn;
  Loader.Load("NoSuch", m, ok); IF NOT ok THEN WriteString("no such module") END; WriteLn
END Dyn.
