// Qt のソースに、neo9 用の部品と、数か所の変更を入れる:  node tools/qtport.mjs qtbase のソース (6.8.3)
import fs from 'node:fs';import path from 'node:path';const [Q]=process.argv.slice(2),R=path.resolve(import.meta.dirname,'..')+'/qt/';
// 中身が変わったときだけ書く (組み立て直しを減らすため)
const put=(p,d)=>{fs.mkdirSync(path.dirname(p),{recursive:true});if(!fs.existsSync(p)||fs.readFileSync(p,'utf8')!==d)fs.writeFileSync(p,d);},cp=(a,b)=>{for(const f of fs.readdirSync(a,{withFileTypes:true}))f.isDirectory()?cp(a+'/'+f.name,b+'/'+f.name):put(b+'/'+f.name,fs.readFileSync(a+'/'+f.name,'utf8'));};
const ed=(f,a,b)=>{const p=Q+'/'+f,s=fs.readFileSync(p,'utf8');if(s.includes(b))return;if(!s.includes(a))throw new Error(f+': '+a);fs.writeFileSync(p,s.replace(a,()=>b));};
cp(R+'core',Q+'/src/corelib/kernel');
cp(R+'qpa',Q+'/src/plugins/platforms/neo9');cp(R+'compat',Q+'/mkspecs/neo9-clang/compat');
put(Q+'/mkspecs/neo9-clang/qmake.conf','MAKEFILE_GENERATOR=UNIX\nQMAKE_PLATFORM=neo9\ninclude(../common/unix.conf)\nload(qt_config)\n');put(Q+'/mkspecs/neo9-clang/qplatformdefs.h',fs.readFileSync(Q+'/mkspecs/common/posix/qplatformdefs.h','utf8').replace('"../c89/','"../common/c89/').replace('#include <signal.h>','#define QT_NO_SOCKET_H\n#include <signal.h>\n#include <sys/socket.h>\n#include "compat/n9compat.h"'));
ed('src/corelib/global/qsystemdetection.h','#elif defined(__MAKEDEPEND__)','#elif defined(__wasi__)\n#  ifndef Q_OS_NEO9\n#    define Q_OS_NEO9\n#  endif\n#elif defined(__MAKEDEPEND__)');
ed('src/plugins/platforms/CMakeLists.txt','if(WASM)\n','if(WASI)\n    add_subdirectory(neo9)\nendif()\nif(WASM)\n');
ed('src/corelib/CMakeLists.txt','qt_internal_extend_target(Core CONDITION UNIX AND NOT WASM\n    SOURCES\n        kernel/qeventdispatcher_unix.cpp kernel/qeventdispatcher_unix_p.h','qt_internal_extend_target(Core CONDITION WASI\n    SOURCES\n        kernel/qeventdispatcher_neo9.cpp kernel/qeventdispatcher_neo9_p.h\n)\n\nqt_internal_extend_target(Core CONDITION UNIX AND NOT WASM AND NOT WASI\n    SOURCES\n        kernel/qeventdispatcher_unix.cpp kernel/qeventdispatcher_unix_p.h');
ed('src/corelib/thread/qthread_unix.cpp','#elif defined(Q_OS_WASM)\n    return new QEventDispatcherWasm();','#elif defined(Q_OS_NEO9)\n    return new QEventDispatcherNeo9;\n#elif defined(Q_OS_WASM)\n    return new QEventDispatcherWasm();');
if(fs.existsSync(R+'patch.mjs'))(await import(R+'patch.mjs')).default(ed,Q,fs);
console.log('ok');
