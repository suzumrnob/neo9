// サービスワーカー。複数コアでメモリーを共有するには応答に COOP/COEP の見出しが要るが、GitHub Pages では付けられないので、ここで付ける。
// ついでに一度見たファイルを控えておき、つながらないときにも動くようにする
const C='neo9-1';
self.addEventListener('install',()=>self.skipWaiting());
self.addEventListener('activate',e=>e.waitUntil((async()=>{for(const k of await caches.keys())if(k.startsWith('neo9-')&&k!==C)await caches.delete(k);await self.clients.claim();})()));
const wrap=r=>{const h=new Headers(r.headers);h.set('Cross-Origin-Opener-Policy','same-origin');h.set('Cross-Origin-Embedder-Policy','require-corp');h.set('Cross-Origin-Resource-Policy','same-origin');return new Response(r.body,{status:r.status,statusText:r.statusText,headers:h});};
self.addEventListener('fetch',e=>{const q=e.request;if(q.method!=='GET'||new URL(q.url).origin!==location.origin)return;const big=/\.n9p$|version\.json$/.test(new URL(q.url).pathname);e.respondWith((async()=>{const c=await caches.open(C);try{const r=await fetch(q,{cache:'no-cache'});// 控えと同じ中身なら書き直さない (遅い USB で、読み直すたびに全部を書くのを避ける)
if(r.ok&&!big){const k=r.clone(),g=r.headers.get('etag');e.waitUntil(c.match(q,{ignoreSearch:true}).then(o=>g&&o?.headers.get('etag')===g?0:c.delete(q,{ignoreSearch:true}).then(()=>c.put(q,k))));};return r.status?wrap(r):r;}catch(x){const r=await c.match(q,{ignoreSearch:true});if(r)return wrap(r);throw x;}})());});
