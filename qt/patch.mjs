// neo9 に合わせた、Qt のソースの小さな変更 (tools/qtport.mjs から呼ばれる)
export default(ed,Q,fs)=>{
ed('src/corelib/thread/qthread_unix.cpp','#if !defined(Q_OS_WASM)\n#  include <private/qeventdispatcher_unix_p.h>','#if defined(Q_OS_NEO9)\n#  include <private/qeventdispatcher_neo9_p.h>\n#elif !defined(Q_OS_WASM)\n#  include <private/qeventdispatcher_unix_p.h>');
const env='src/corelib/global/qtenvironmentvariables.cpp';
ed(env,'QT_BEGIN_NAMESPACE','#ifdef Q_OS_NEO9\n#include <qplatformdefs.h>\n#define localtime n9_localtime\n#define mktime n9_mktime\n#endif\n\nQT_BEGIN_NAMESPACE');
ed('src/corelib/io/qstandardpaths_unix.cpp','QT_BEGIN_NAMESPACE','#ifdef Q_OS_NEO9\n#include <qplatformdefs.h>\n#endif\n\nQT_BEGIN_NAMESPACE');
ed('src/corelib/kernel/qcore_unix_p.h','#include <string.h>\n#include <sys/types.h>','#include <qplatformdefs.h>\n#include <string.h>\n#include <sys/types.h>');
ed('src/gui/CMakeLists.txt','qt_internal_extend_target(Gui CONDITION UNIX AND NOT WASM\n    SOURCES\n        platform/unix/qgenericunixeventdispatcher.cpp','qt_internal_extend_target(Gui CONDITION UNIX AND NOT WASM AND NOT WASI\n    SOURCES\n        platform/unix/qgenericunixeventdispatcher.cpp');
ed('src/plugins/platforms/CMakeLists.txt','if(NOT ANDROID AND NOT WASM)\n    add_subdirectory(minimal)','if(NOT ANDROID AND NOT WASM AND NOT WASI)\n    add_subdirectory(minimal)');
ed('src/plugins/platforms/CMakeLists.txt','if(QT_FEATURE_freetype AND NOT ANDROID AND NOT WASM)','if(QT_FEATURE_freetype AND NOT ANDROID AND NOT WASM AND NOT WASI)');
ed('src/widgets/dialogs/qfiledialog.cpp','!defined(Q_OS_OPENBSD) && !defined(Q_OS_WASM)\n','!defined(Q_OS_OPENBSD) && !defined(Q_OS_WASM) && !defined(Q_OS_NEO9)\n');
ed('src/corelib/global/qmalloc.cpp','#include "qmalloc.h"','#include "qglobal.h"\n#include "qmalloc.h"');
ed('src/corelib/global/qassert.cpp','#include "qassert.h"','#define QT_NO_EXCEPTIONS\n#include "qassert.h"');
ed('src/corelib/io/qlockfile_unix.cpp','#include <sys/file.h>  // flock','#include <sys/file.h>  // flock\n#ifdef Q_OS_NEO9\nstatic int n9_flock(int, int) { return 0; }\n#define flock(a, b) n9_flock(a, b)\n#endif');
// 並べ方の細かい指定がなくても困らないので、そのたびに端末へ注意を出さない
{const f=Q+'/src/corelib/text/qcollator_posix.cpp',c=fs.readFileSync(f,'utf8'),n=c.replace(/\n( *)qWarning\("(Case insensitive|Numeric mode|Ignoring)/g,'\n$1if (false) qWarning("$2');if(n!==c)fs.writeFileSync(f,n);}
{const f=Q+'/src/corelib/CMakeLists.txt',c=fs.readFileSync(f,'utf8');const n=c.replace(/\n +EXCEPTIONS\n/,'\n');if(n!==c)fs.writeFileSync(f,n);}
};
