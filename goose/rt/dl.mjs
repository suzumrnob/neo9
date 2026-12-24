// rt/n9dl.txt を作る。部品モジュールは標準の関数を持たず、呼ぶ側から借りる。その名前を、リンクのときに外へ出す
//   1 行目: いつも    2 行目: Modula-2 の部品を使うときに足すもの (窓の Gfx G3 Snd は入れない)。これにないものは、組み立てるときに部品の中を見て足す (n9main.h の N9Lend)
import fs from 'node:fs';
const C=`malloc calloc realloc free abort exit atexit atoi atol atoll atof strtol strtoll strtoul strtoull strtod strtof qsort bsearch rand srand abs labs getenv
memcpy memmove memset memcmp memchr strlen strnlen strcpy strncpy strcat strncat strcmp strncmp strcasecmp strncasecmp strchr strrchr strstr strspn strcspn strpbrk strtok strdup strerror
printf fprintf sprintf snprintf vprintf vfprintf vsprintf vsnprintf puts putchar putc fputc fputs getchar getc fgetc fgets ungetc sscanf fscanf scanf fopen fclose fread fwrite fseek ftell fflush feof ferror remove rename perror stdin stdout stderr
isalpha isdigit isalnum isspace isupper islower ispunct isprint isxdigit toupper tolower
sin cos tan asin acos atan atan2 sinh cosh tanh exp exp2 expm1 log log2 log10 log1p pow sqrt cbrt hypot floor ceil round trunc fmod remainder ldexp frexp modf lround rint fmin fmax
sinf cosf tanf asinf acosf atanf atan2f expf exp2f logf log2f log10f powf sqrtf cbrtf hypotf floorf ceilf roundf truncf fmodf lroundf fminf fmaxf
time clock localtime gmtime mktime strftime clock_gettime usleep errmsg timeof`.split(/\s+/);
export default ()=>{const D='lang/m2lib/',M=fs.readFileSync('lang/m2main.js','utf8').match(/LIB=new Set\(\[([^\]]*)\]/)[1].match(/\w+/g);
const m2=['_m2es','InOut_Done','InOut_termCH','RealInOut_Done',...M.concat('RealInOut','Strings').filter(n=>fs.existsSync(D+n+'.def')).flatMap(n=>[...fs.readFileSync(D+n+'.def','utf8').replace(/\(\*[^]*?\*\)/g,'').matchAll(/PROCEDURE\s+(\w+)/g)].map(m=>`${n}_${m[1]}`))];
const x=a=>'-Wl,'+[...new Set(a)].map(n=>'--export='+n).join(',');return Buffer.from(`${x(C)}\n/h0/PKG/goose/rt/n9m2.o /h0/PKG/goose/rt/RealInOut.o /h0/PKG/goose/rt/Strings.o ${x(m2)}\n`);};
