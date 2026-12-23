// 音のスレッド (AudioWorklet)。プロセスの共有メモリーの中の輪から、波形を直接読んで鳴らす
// 並び (sdl/neo9_audio.c と同じ): 周波数 チャンネル 大きさ 場所 読む所 書く所
registerProcessor('neo9-ring',class extends AudioWorkletProcessor{constructor(o){super();const{buffer,ptr}=o.processorOptions;this.i=new Int32Array(buffer,ptr,6);this.ch=this.i[1];this.m=this.i[2]-1;this.f=new Float32Array(buffer,this.i[3],this.i[2]*this.ch);this.on=true;this.port.onmessage=()=>{this.on=false;};}
process(_,[o]){if(!this.on)return false;const{i,f,m,ch}=this,rd=Atomics.load(i,4),n=o[0].length,k=Math.min(n,(Atomics.load(i,5)-rd)|0);for(let c=0;c<o.length;c++){const s=o[c],q=c<ch?c:0;for(let x=0;x<k;x++)s[x]=f[((rd+x)&m)*ch+q];}if(k>0)Atomics.store(i,4,(rd+k)|0);return true;}});
