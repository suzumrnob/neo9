// デスクトップ。中身は GitHub の suzumrnob/neo9-desk と同じ物を、ext/neo9-desk/ に取っておく。版と並びは、その neo9.json で決まる
export default async(k,fs)=>{const D=k.src('neo9-desk/'),{files,about,...m}=JSON.parse(fs.readFileSync(D+'neo9.json','utf8'));for(const f of files)k.file(f,D+f);
return{...m,author:'suzumrnob',home:'https://github.com/suzumrnob/neo9-desk',about:['アイコンを押してアプリを始め、フォルダーとファイルを開きます。PIANO、メモ帳、お絵かき、9eye、端末つき。','初めて入れるときは、ピアノと Qt と 9eye も一緒に入ります (合わせて約 45 MB)。',...about]};};
