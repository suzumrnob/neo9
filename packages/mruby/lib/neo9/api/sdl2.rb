# 組み立てで作られる (tools/rbapi.mjs)。SDL 2 の見出しから
module Neo9
  API = {} unless const_defined?(:API)
  API["SDL2"] = "\n"
  API["SDL2"] << <<'END'
SDL_GetPlatform string SDL_GetPlatform()
SDL_malloc void * SDL_malloc(unsigned long)
SDL_calloc void * SDL_calloc(unsigned long, unsigned long)
SDL_realloc void * SDL_realloc(void *, unsigned long)
SDL_free void SDL_free(void *)
SDL_GetOriginalMemoryFunctions void SDL_GetOriginalMemoryFunctions(void *, void *, void *, void *)
SDL_GetMemoryFunctions void SDL_GetMemoryFunctions(void *, void *, void *, void *)
SDL_SetMemoryFunctions int SDL_SetMemoryFunctions(void *, void *, void *, void *)
SDL_GetNumAllocations int SDL_GetNumAllocations()
SDL_getenv char * SDL_getenv(char *)
SDL_setenv int SDL_setenv(char *, char *, int)
SDL_qsort void SDL_qsort(void *, unsigned long, unsigned long, void *)
SDL_bsearch void * SDL_bsearch(void *, void *, unsigned long, unsigned long, void *)
SDL_abs int SDL_abs(int)
SDL_isalpha int SDL_isalpha(int)
SDL_isalnum int SDL_isalnum(int)
SDL_isblank int SDL_isblank(int)
SDL_iscntrl int SDL_iscntrl(int)
SDL_isdigit int SDL_isdigit(int)
SDL_isxdigit int SDL_isxdigit(int)
SDL_ispunct int SDL_ispunct(int)
SDL_isspace int SDL_isspace(int)
SDL_isupper int SDL_isupper(int)
SDL_islower int SDL_islower(int)
SDL_isprint int SDL_isprint(int)
SDL_isgraph int SDL_isgraph(int)
SDL_toupper int SDL_toupper(int)
SDL_tolower int SDL_tolower(int)
SDL_crc16 unsigned short SDL_crc16(unsigned short, void *, unsigned long)
SDL_crc32 unsigned int SDL_crc32(unsigned int, void *, unsigned long)
SDL_memset void * SDL_memset(void *, int, unsigned long)
SDL_memset4 void SDL_memset4(void *, unsigned int, unsigned long)
SDL_memcpy void * SDL_memcpy(void *, void *, unsigned long)
SDL_memmove void * SDL_memmove(void *, void *, unsigned long)
SDL_memcmp int SDL_memcmp(void *, void *, unsigned long)
SDL_wcslen unsigned long SDL_wcslen(int *)
SDL_wcslcpy unsigned long SDL_wcslcpy(int *, int *, unsigned long)
SDL_wcslcat unsigned long SDL_wcslcat(int *, int *, unsigned long)
SDL_wcsdup int * SDL_wcsdup(int *)
SDL_wcsstr int * SDL_wcsstr(int *, int *)
SDL_wcscmp int SDL_wcscmp(int *, int *)
SDL_wcsncmp int SDL_wcsncmp(int *, int *, unsigned long)
SDL_wcscasecmp int SDL_wcscasecmp(int *, int *)
SDL_wcsncasecmp int SDL_wcsncasecmp(int *, int *, unsigned long)
SDL_strlen unsigned long SDL_strlen(char *)
SDL_strlcpy unsigned long SDL_strlcpy(char *, char *, unsigned long)
SDL_utf8strlcpy unsigned long SDL_utf8strlcpy(char *, char *, unsigned long)
SDL_strlcat unsigned long SDL_strlcat(char *, char *, unsigned long)
SDL_strdup char * SDL_strdup(char *)
SDL_strrev char * SDL_strrev(char *)
SDL_strupr char * SDL_strupr(char *)
SDL_strlwr char * SDL_strlwr(char *)
SDL_strchr char * SDL_strchr(char *, int)
SDL_strrchr char * SDL_strrchr(char *, int)
SDL_strstr char * SDL_strstr(char *, char *)
SDL_strcasestr char * SDL_strcasestr(char *, char *)
SDL_strtokr char * SDL_strtokr(char *, char *, unsigned int *)
SDL_utf8strlen unsigned long SDL_utf8strlen(char *)
SDL_utf8strnlen unsigned long SDL_utf8strnlen(char *, unsigned long)
SDL_itoa char * SDL_itoa(int, char *, int)
SDL_uitoa char * SDL_uitoa(unsigned int, char *, int)
SDL_ltoa char * SDL_ltoa(long, char *, int)
SDL_ultoa char * SDL_ultoa(unsigned long, char *, int)
SDL_lltoa char * SDL_lltoa(long long, char *, int)
SDL_ulltoa char * SDL_ulltoa(unsigned long long, char *, int)
SDL_atoi int SDL_atoi(char *)
SDL_atof double SDL_atof(char *)
SDL_strtol long SDL_strtol(char *, unsigned int *, int)
SDL_strtoul unsigned long SDL_strtoul(char *, unsigned int *, int)
SDL_strtoll long long SDL_strtoll(char *, unsigned int *, int)
SDL_strtoull unsigned long long SDL_strtoull(char *, unsigned int *, int)
SDL_strtod double SDL_strtod(char *, unsigned int *)
SDL_strcmp int SDL_strcmp(char *, char *)
SDL_strncmp int SDL_strncmp(char *, char *, unsigned long)
SDL_strcasecmp int SDL_strcasecmp(char *, char *)
SDL_strncasecmp int SDL_strncasecmp(char *, char *, unsigned long)
SDL_vsscanf int SDL_vsscanf(char *, char *, void *)
SDL_vsnprintf int SDL_vsnprintf(char *, unsigned long, char *, void *)
SDL_vasprintf int SDL_vasprintf(unsigned int *, char *, void *)
SDL_acos double SDL_acos(double)
SDL_acosf float SDL_acosf(float)
SDL_asin double SDL_asin(double)
SDL_asinf float SDL_asinf(float)
SDL_atan double SDL_atan(double)
SDL_atanf float SDL_atanf(float)
SDL_atan2 double SDL_atan2(double, double)
SDL_atan2f float SDL_atan2f(float, float)
SDL_ceil double SDL_ceil(double)
SDL_ceilf float SDL_ceilf(float)
SDL_copysign double SDL_copysign(double, double)
SDL_copysignf float SDL_copysignf(float, float)
SDL_cos double SDL_cos(double)
SDL_cosf float SDL_cosf(float)
SDL_exp double SDL_exp(double)
SDL_expf float SDL_expf(float)
SDL_fabs double SDL_fabs(double)
SDL_fabsf float SDL_fabsf(float)
SDL_floor double SDL_floor(double)
SDL_floorf float SDL_floorf(float)
SDL_trunc double SDL_trunc(double)
SDL_truncf float SDL_truncf(float)
SDL_fmod double SDL_fmod(double, double)
SDL_fmodf float SDL_fmodf(float, float)
SDL_log double SDL_log(double)
SDL_logf float SDL_logf(float)
SDL_log10 double SDL_log10(double)
SDL_log10f float SDL_log10f(float)
SDL_pow double SDL_pow(double, double)
SDL_powf float SDL_powf(float, float)
SDL_round double SDL_round(double)
SDL_roundf float SDL_roundf(float)
SDL_lround long SDL_lround(double)
SDL_lroundf long SDL_lroundf(float)
SDL_scalbn double SDL_scalbn(double, int)
SDL_scalbnf float SDL_scalbnf(float, int)
SDL_sin double SDL_sin(double)
SDL_sinf float SDL_sinf(float)
SDL_sqrt double SDL_sqrt(double)
SDL_sqrtf float SDL_sqrtf(float)
SDL_tan double SDL_tan(double)
SDL_tanf float SDL_tanf(float)
SDL_iconv_open void * SDL_iconv_open(char *, char *)
SDL_iconv_close int SDL_iconv_close(void *)
SDL_iconv unsigned long SDL_iconv(void *, unsigned int *, unsigned long *, unsigned int *, unsigned long *)
SDL_iconv_string char * SDL_iconv_string(char *, char *, char *, unsigned long)
SDL_memcpy4 void * SDL_memcpy4(void *, void *, unsigned long)
SDL_size_mul_overflow int SDL_size_mul_overflow(unsigned long, unsigned long, unsigned long *)
SDL_size_add_overflow int SDL_size_add_overflow(unsigned long, unsigned long, unsigned long *)
SDL_main int SDL_main(int, unsigned int *)
SDL_SetMainReady void SDL_SetMainReady()
SDL_ReportAssertion int SDL_ReportAssertion(void *, char *, char *, int)
SDL_SetAssertionHandler void SDL_SetAssertionHandler(void *, void *)
SDL_GetDefaultAssertionHandler void * SDL_GetDefaultAssertionHandler()
SDL_GetAssertionHandler void * SDL_GetAssertionHandler(unsigned int *)
SDL_GetAssertionReport void * SDL_GetAssertionReport()
SDL_ResetAssertionReport void SDL_ResetAssertionReport()
SDL_AtomicTryLock int SDL_AtomicTryLock(int *)
SDL_AtomicLock void SDL_AtomicLock(int *)
SDL_AtomicUnlock void SDL_AtomicUnlock(int *)
SDL_MemoryBarrierReleaseFunction void SDL_MemoryBarrierReleaseFunction()
SDL_MemoryBarrierAcquireFunction void SDL_MemoryBarrierAcquireFunction()
SDL_AtomicCAS int SDL_AtomicCAS(void *, int, int)
SDL_AtomicSet int SDL_AtomicSet(void *, int)
SDL_AtomicGet int SDL_AtomicGet(void *)
SDL_AtomicAdd int SDL_AtomicAdd(void *, int)
SDL_AtomicCASPtr int SDL_AtomicCASPtr(unsigned int *, void *, void *)
SDL_AtomicSetPtr void * SDL_AtomicSetPtr(unsigned int *, void *)
SDL_AtomicGetPtr void * SDL_AtomicGetPtr(unsigned int *)
SDL_GetError string SDL_GetError()
SDL_GetErrorMsg char * SDL_GetErrorMsg(char *, int)
SDL_ClearError void SDL_ClearError()
SDL_Error int SDL_Error(int)
SDL_SwapFloat float SDL_SwapFloat(float)
SDL_CreateMutex void * SDL_CreateMutex()
SDL_LockMutex int SDL_LockMutex(void *)
SDL_TryLockMutex int SDL_TryLockMutex(void *)
SDL_UnlockMutex int SDL_UnlockMutex(void *)
SDL_DestroyMutex void SDL_DestroyMutex(void *)
SDL_CreateSemaphore void * SDL_CreateSemaphore(unsigned int)
SDL_DestroySemaphore void SDL_DestroySemaphore(void *)
SDL_SemWait int SDL_SemWait(void *)
SDL_SemTryWait int SDL_SemTryWait(void *)
SDL_SemWaitTimeout int SDL_SemWaitTimeout(void *, unsigned int)
SDL_SemPost int SDL_SemPost(void *)
SDL_SemValue unsigned int SDL_SemValue(void *)
SDL_CreateCond void * SDL_CreateCond()
SDL_DestroyCond void SDL_DestroyCond(void *)
SDL_CondSignal int SDL_CondSignal(void *)
SDL_CondBroadcast int SDL_CondBroadcast(void *)
SDL_CondWait int SDL_CondWait(void *, void *)
SDL_CondWaitTimeout int SDL_CondWaitTimeout(void *, void *, unsigned int)
SDL_CreateThread void * SDL_CreateThread(void *, char *, void *)
SDL_CreateThreadWithStackSize void * SDL_CreateThreadWithStackSize(void *, char *, unsigned long, void *)
SDL_GetThreadName string SDL_GetThreadName(void *)
SDL_ThreadID unsigned long SDL_ThreadID()
SDL_GetThreadID unsigned long SDL_GetThreadID(void *)
SDL_SetThreadPriority int SDL_SetThreadPriority(int)
SDL_WaitThread void SDL_WaitThread(void *, int *)
SDL_DetachThread void SDL_DetachThread(void *)
SDL_TLSCreate unsigned int SDL_TLSCreate()
SDL_TLSGet void * SDL_TLSGet(unsigned int)
SDL_TLSSet int SDL_TLSSet(unsigned int, void *, void *)
SDL_TLSCleanup void SDL_TLSCleanup()
SDL_RWFromFile void * SDL_RWFromFile(char *, char *)
SDL_RWFromFP void * SDL_RWFromFP(void *, int)
SDL_RWFromMem void * SDL_RWFromMem(void *, int)
SDL_RWFromConstMem void * SDL_RWFromConstMem(void *, int)
SDL_AllocRW void * SDL_AllocRW()
SDL_FreeRW void SDL_FreeRW(void *)
SDL_RWsize long long SDL_RWsize(void *)
SDL_RWseek long long SDL_RWseek(void *, long long, int)
SDL_RWtell long long SDL_RWtell(void *)
SDL_RWread unsigned long SDL_RWread(void *, void *, unsigned long, unsigned long)
SDL_RWwrite unsigned long SDL_RWwrite(void *, void *, unsigned long, unsigned long)
SDL_RWclose int SDL_RWclose(void *)
SDL_LoadFile_RW void * SDL_LoadFile_RW(void *, unsigned long *, int)
SDL_LoadFile void * SDL_LoadFile(char *, unsigned long *)
SDL_ReadU8 unsigned char SDL_ReadU8(void *)
SDL_ReadLE16 unsigned short SDL_ReadLE16(void *)
SDL_ReadBE16 unsigned short SDL_ReadBE16(void *)
SDL_ReadLE32 unsigned int SDL_ReadLE32(void *)
SDL_ReadBE32 unsigned int SDL_ReadBE32(void *)
SDL_ReadLE64 unsigned long long SDL_ReadLE64(void *)
SDL_ReadBE64 unsigned long long SDL_ReadBE64(void *)
SDL_WriteU8 unsigned long SDL_WriteU8(void *, unsigned char)
SDL_WriteLE16 unsigned long SDL_WriteLE16(void *, unsigned short)
SDL_WriteBE16 unsigned long SDL_WriteBE16(void *, unsigned short)
SDL_WriteLE32 unsigned long SDL_WriteLE32(void *, unsigned int)
SDL_WriteBE32 unsigned long SDL_WriteBE32(void *, unsigned int)
SDL_WriteLE64 unsigned long SDL_WriteLE64(void *, unsigned long long)
SDL_WriteBE64 unsigned long SDL_WriteBE64(void *, unsigned long long)
SDL_GetNumAudioDrivers int SDL_GetNumAudioDrivers()
SDL_GetAudioDriver string SDL_GetAudioDriver(int)
SDL_AudioInit int SDL_AudioInit(char *)
SDL_AudioQuit void SDL_AudioQuit()
SDL_GetCurrentAudioDriver string SDL_GetCurrentAudioDriver()
SDL_OpenAudio int SDL_OpenAudio(void *, void *)
SDL_GetNumAudioDevices int SDL_GetNumAudioDevices(int)
SDL_GetAudioDeviceName string SDL_GetAudioDeviceName(int, int)
SDL_GetAudioDeviceSpec int SDL_GetAudioDeviceSpec(int, int, void *)
SDL_GetDefaultAudioInfo int SDL_GetDefaultAudioInfo(unsigned int *, void *, int)
SDL_OpenAudioDevice unsigned int SDL_OpenAudioDevice(char *, int, void *, void *, int)
SDL_GetAudioStatus int SDL_GetAudioStatus()
SDL_GetAudioDeviceStatus int SDL_GetAudioDeviceStatus(unsigned int)
SDL_PauseAudio void SDL_PauseAudio(int)
SDL_PauseAudioDevice void SDL_PauseAudioDevice(unsigned int, int)
SDL_LoadWAV_RW void * SDL_LoadWAV_RW(void *, int, void *, unsigned int *, unsigned int *)
SDL_FreeWAV void SDL_FreeWAV(unsigned char *)
SDL_BuildAudioCVT int SDL_BuildAudioCVT(void *, unsigned short, unsigned char, int, unsigned short, unsigned char, int)
SDL_ConvertAudio int SDL_ConvertAudio(void *)
SDL_NewAudioStream void * SDL_NewAudioStream(unsigned short, unsigned char, int, unsigned short, unsigned char, int)
SDL_AudioStreamPut int SDL_AudioStreamPut(void *, void *, int)
SDL_AudioStreamGet int SDL_AudioStreamGet(void *, void *, int)
SDL_AudioStreamAvailable int SDL_AudioStreamAvailable(void *)
SDL_AudioStreamFlush int SDL_AudioStreamFlush(void *)
SDL_AudioStreamClear void SDL_AudioStreamClear(void *)
SDL_FreeAudioStream void SDL_FreeAudioStream(void *)
SDL_MixAudio void SDL_MixAudio(unsigned char *, unsigned char *, unsigned int, int)
SDL_MixAudioFormat void SDL_MixAudioFormat(unsigned char *, unsigned char *, unsigned short, unsigned int, int)
SDL_QueueAudio int SDL_QueueAudio(unsigned int, void *, unsigned int)
SDL_DequeueAudio unsigned int SDL_DequeueAudio(unsigned int, void *, unsigned int)
SDL_GetQueuedAudioSize unsigned int SDL_GetQueuedAudioSize(unsigned int)
SDL_ClearQueuedAudio void SDL_ClearQueuedAudio(unsigned int)
SDL_LockAudio void SDL_LockAudio()
SDL_LockAudioDevice void SDL_LockAudioDevice(unsigned int)
SDL_UnlockAudio void SDL_UnlockAudio()
SDL_UnlockAudioDevice void SDL_UnlockAudioDevice(unsigned int)
SDL_CloseAudio void SDL_CloseAudio()
SDL_CloseAudioDevice void SDL_CloseAudioDevice(unsigned int)
SDL_SetClipboardText int SDL_SetClipboardText(char *)
SDL_GetClipboardText char * SDL_GetClipboardText()
SDL_HasClipboardText int SDL_HasClipboardText()
SDL_SetPrimarySelectionText int SDL_SetPrimarySelectionText(char *)
SDL_GetPrimarySelectionText char * SDL_GetPrimarySelectionText()
SDL_HasPrimarySelectionText int SDL_HasPrimarySelectionText()
SDL_GetCPUCount int SDL_GetCPUCount()
SDL_GetCPUCacheLineSize int SDL_GetCPUCacheLineSize()
SDL_HasRDTSC int SDL_HasRDTSC()
SDL_HasAltiVec int SDL_HasAltiVec()
SDL_HasMMX int SDL_HasMMX()
SDL_Has3DNow int SDL_Has3DNow()
SDL_HasSSE int SDL_HasSSE()
SDL_HasSSE2 int SDL_HasSSE2()
SDL_HasSSE3 int SDL_HasSSE3()
SDL_HasSSE41 int SDL_HasSSE41()
SDL_HasSSE42 int SDL_HasSSE42()
SDL_HasAVX int SDL_HasAVX()
SDL_HasAVX2 int SDL_HasAVX2()
SDL_HasAVX512F int SDL_HasAVX512F()
SDL_HasARMSIMD int SDL_HasARMSIMD()
SDL_HasNEON int SDL_HasNEON()
SDL_HasLSX int SDL_HasLSX()
SDL_HasLASX int SDL_HasLASX()
SDL_GetSystemRAM int SDL_GetSystemRAM()
SDL_SIMDGetAlignment unsigned long SDL_SIMDGetAlignment()
SDL_SIMDAlloc void * SDL_SIMDAlloc(unsigned long)
SDL_SIMDRealloc void * SDL_SIMDRealloc(void *, unsigned long)
SDL_SIMDFree void SDL_SIMDFree(void *)
SDL_GetPixelFormatName string SDL_GetPixelFormatName(unsigned int)
SDL_PixelFormatEnumToMasks int SDL_PixelFormatEnumToMasks(unsigned int, int *, unsigned int *, unsigned int *, unsigned int *, unsigned int *)
SDL_MasksToPixelFormatEnum unsigned int SDL_MasksToPixelFormatEnum(int, unsigned int, unsigned int, unsigned int, unsigned int)
SDL_AllocFormat void * SDL_AllocFormat(unsigned int)
SDL_FreeFormat void SDL_FreeFormat(void *)
SDL_AllocPalette void * SDL_AllocPalette(int)
SDL_SetPixelFormatPalette int SDL_SetPixelFormatPalette(void *, void *)
SDL_SetPaletteColors int SDL_SetPaletteColors(void *, void *, int, int)
SDL_FreePalette void SDL_FreePalette(void *)
SDL_MapRGB unsigned int SDL_MapRGB(void *, unsigned char, unsigned char, unsigned char)
SDL_MapRGBA unsigned int SDL_MapRGBA(void *, unsigned char, unsigned char, unsigned char, unsigned char)
SDL_GetRGB void SDL_GetRGB(unsigned int, void *, unsigned char *, unsigned char *, unsigned char *)
SDL_GetRGBA void SDL_GetRGBA(unsigned int, void *, unsigned char *, unsigned char *, unsigned char *, unsigned char *)
SDL_CalculateGammaRamp void SDL_CalculateGammaRamp(float, unsigned short *)
SDL_PointInRect int SDL_PointInRect(void *, void *)
SDL_RectEmpty int SDL_RectEmpty(void *)
SDL_RectEquals int SDL_RectEquals(void *, void *)
SDL_HasIntersection int SDL_HasIntersection(void *, void *)
SDL_IntersectRect int SDL_IntersectRect(void *, void *, void *)
SDL_UnionRect void SDL_UnionRect(void *, void *, void *)
SDL_EnclosePoints int SDL_EnclosePoints(void *, int, void *, void *)
SDL_IntersectRectAndLine int SDL_IntersectRectAndLine(void *, int *, int *, int *, int *)
SDL_PointInFRect int SDL_PointInFRect(void *, void *)
SDL_FRectEmpty int SDL_FRectEmpty(void *)
SDL_FRectEqualsEpsilon int SDL_FRectEqualsEpsilon(void *, void *, float)
SDL_FRectEquals int SDL_FRectEquals(void *, void *)
SDL_HasIntersectionF int SDL_HasIntersectionF(void *, void *)
SDL_IntersectFRect int SDL_IntersectFRect(void *, void *, void *)
SDL_UnionFRect void SDL_UnionFRect(void *, void *, void *)
SDL_EncloseFPoints int SDL_EncloseFPoints(void *, int, void *, void *)
SDL_IntersectFRectAndLine int SDL_IntersectFRectAndLine(void *, float *, float *, float *, float *)
SDL_ComposeCustomBlendMode int SDL_ComposeCustomBlendMode(int, int, int, int, int, int)
SDL_CreateRGBSurface void * SDL_CreateRGBSurface(unsigned int, int, int, int, unsigned int, unsigned int, unsigned int, unsigned int)
SDL_CreateRGBSurfaceWithFormat void * SDL_CreateRGBSurfaceWithFormat(unsigned int, int, int, int, unsigned int)
SDL_CreateRGBSurfaceFrom void * SDL_CreateRGBSurfaceFrom(void *, int, int, int, int, unsigned int, unsigned int, unsigned int, unsigned int)
SDL_CreateRGBSurfaceWithFormatFrom void * SDL_CreateRGBSurfaceWithFormatFrom(void *, int, int, int, int, unsigned int)
SDL_FreeSurface void SDL_FreeSurface(void *)
SDL_SetSurfacePalette int SDL_SetSurfacePalette(void *, void *)
SDL_LockSurface int SDL_LockSurface(void *)
SDL_UnlockSurface void SDL_UnlockSurface(void *)
SDL_LoadBMP_RW void * SDL_LoadBMP_RW(void *, int)
SDL_SaveBMP_RW int SDL_SaveBMP_RW(void *, void *, int)
SDL_SetSurfaceRLE int SDL_SetSurfaceRLE(void *, int)
SDL_HasSurfaceRLE int SDL_HasSurfaceRLE(void *)
SDL_SetColorKey int SDL_SetColorKey(void *, int, unsigned int)
SDL_HasColorKey int SDL_HasColorKey(void *)
SDL_GetColorKey int SDL_GetColorKey(void *, unsigned int *)
SDL_SetSurfaceColorMod int SDL_SetSurfaceColorMod(void *, unsigned char, unsigned char, unsigned char)
SDL_GetSurfaceColorMod int SDL_GetSurfaceColorMod(void *, unsigned char *, unsigned char *, unsigned char *)
SDL_SetSurfaceAlphaMod int SDL_SetSurfaceAlphaMod(void *, unsigned char)
SDL_GetSurfaceAlphaMod int SDL_GetSurfaceAlphaMod(void *, unsigned char *)
SDL_SetSurfaceBlendMode int SDL_SetSurfaceBlendMode(void *, int)
SDL_GetSurfaceBlendMode int SDL_GetSurfaceBlendMode(void *, int)
SDL_SetClipRect int SDL_SetClipRect(void *, void *)
SDL_GetClipRect void SDL_GetClipRect(void *, void *)
SDL_DuplicateSurface void * SDL_DuplicateSurface(void *)
SDL_ConvertSurface void * SDL_ConvertSurface(void *, void *, unsigned int)
SDL_ConvertSurfaceFormat void * SDL_ConvertSurfaceFormat(void *, unsigned int, unsigned int)
SDL_ConvertPixels int SDL_ConvertPixels(int, int, unsigned int, void *, int, unsigned int, void *, int)
SDL_PremultiplyAlpha int SDL_PremultiplyAlpha(int, int, unsigned int, void *, int, unsigned int, void *, int)
SDL_FillRect int SDL_FillRect(void *, void *, unsigned int)
SDL_FillRects int SDL_FillRects(void *, void *, int, unsigned int)
SDL_UpperBlit int SDL_UpperBlit(void *, void *, void *, void *)
SDL_LowerBlit int SDL_LowerBlit(void *, void *, void *, void *)
SDL_SoftStretch int SDL_SoftStretch(void *, void *, void *, void *)
SDL_SoftStretchLinear int SDL_SoftStretchLinear(void *, void *, void *, void *)
SDL_UpperBlitScaled int SDL_UpperBlitScaled(void *, void *, void *, void *)
SDL_LowerBlitScaled int SDL_LowerBlitScaled(void *, void *, void *, void *)
SDL_SetYUVConversionMode void SDL_SetYUVConversionMode(int)
SDL_GetYUVConversionMode int SDL_GetYUVConversionMode()
SDL_GetYUVConversionModeForResolution int SDL_GetYUVConversionModeForResolution(int, int)
SDL_GetNumVideoDrivers int SDL_GetNumVideoDrivers()
SDL_GetVideoDriver string SDL_GetVideoDriver(int)
SDL_VideoInit int SDL_VideoInit(char *)
SDL_VideoQuit void SDL_VideoQuit()
SDL_GetCurrentVideoDriver string SDL_GetCurrentVideoDriver()
SDL_GetNumVideoDisplays int SDL_GetNumVideoDisplays()
SDL_GetDisplayName string SDL_GetDisplayName(int)
SDL_GetDisplayBounds int SDL_GetDisplayBounds(int, void *)
SDL_GetDisplayUsableBounds int SDL_GetDisplayUsableBounds(int, void *)
SDL_GetDisplayDPI int SDL_GetDisplayDPI(int, float *, float *, float *)
SDL_GetDisplayOrientation int SDL_GetDisplayOrientation(int)
SDL_GetNumDisplayModes int SDL_GetNumDisplayModes(int)
SDL_GetDisplayMode int SDL_GetDisplayMode(int, int, void *)
SDL_GetDesktopDisplayMode int SDL_GetDesktopDisplayMode(int, void *)
SDL_GetCurrentDisplayMode int SDL_GetCurrentDisplayMode(int, void *)
END
  API["SDL2"] << <<'END'
SDL_GetClosestDisplayMode void * SDL_GetClosestDisplayMode(int, void *, void *)
SDL_GetPointDisplayIndex int SDL_GetPointDisplayIndex(void *)
SDL_GetRectDisplayIndex int SDL_GetRectDisplayIndex(void *)
SDL_GetWindowDisplayIndex int SDL_GetWindowDisplayIndex(void *)
SDL_SetWindowDisplayMode int SDL_SetWindowDisplayMode(void *, void *)
SDL_GetWindowDisplayMode int SDL_GetWindowDisplayMode(void *, void *)
SDL_GetWindowICCProfile void * SDL_GetWindowICCProfile(void *, unsigned long *)
SDL_GetWindowPixelFormat unsigned int SDL_GetWindowPixelFormat(void *)
SDL_CreateWindow void * SDL_CreateWindow(char *, int, int, int, int, unsigned int)
SDL_CreateWindowFrom void * SDL_CreateWindowFrom(void *)
SDL_GetWindowID unsigned int SDL_GetWindowID(void *)
SDL_GetWindowFromID void * SDL_GetWindowFromID(unsigned int)
SDL_GetWindowFlags unsigned int SDL_GetWindowFlags(void *)
SDL_SetWindowTitle void SDL_SetWindowTitle(void *, char *)
SDL_GetWindowTitle string SDL_GetWindowTitle(void *)
SDL_SetWindowIcon void SDL_SetWindowIcon(void *, void *)
SDL_SetWindowData void * SDL_SetWindowData(void *, char *, void *)
SDL_GetWindowData void * SDL_GetWindowData(void *, char *)
SDL_SetWindowPosition void SDL_SetWindowPosition(void *, int, int)
SDL_GetWindowPosition void SDL_GetWindowPosition(void *, int *, int *)
SDL_SetWindowSize void SDL_SetWindowSize(void *, int, int)
SDL_GetWindowSize void SDL_GetWindowSize(void *, int *, int *)
SDL_GetWindowBordersSize int SDL_GetWindowBordersSize(void *, int *, int *, int *, int *)
SDL_GetWindowSizeInPixels void SDL_GetWindowSizeInPixels(void *, int *, int *)
SDL_SetWindowMinimumSize void SDL_SetWindowMinimumSize(void *, int, int)
SDL_GetWindowMinimumSize void SDL_GetWindowMinimumSize(void *, int *, int *)
SDL_SetWindowMaximumSize void SDL_SetWindowMaximumSize(void *, int, int)
SDL_GetWindowMaximumSize void SDL_GetWindowMaximumSize(void *, int *, int *)
SDL_SetWindowBordered void SDL_SetWindowBordered(void *, int)
SDL_SetWindowResizable void SDL_SetWindowResizable(void *, int)
SDL_SetWindowAlwaysOnTop void SDL_SetWindowAlwaysOnTop(void *, int)
SDL_ShowWindow void SDL_ShowWindow(void *)
SDL_HideWindow void SDL_HideWindow(void *)
SDL_RaiseWindow void SDL_RaiseWindow(void *)
SDL_MaximizeWindow void SDL_MaximizeWindow(void *)
SDL_MinimizeWindow void SDL_MinimizeWindow(void *)
SDL_RestoreWindow void SDL_RestoreWindow(void *)
SDL_SetWindowFullscreen int SDL_SetWindowFullscreen(void *, unsigned int)
SDL_HasWindowSurface int SDL_HasWindowSurface(void *)
SDL_GetWindowSurface void * SDL_GetWindowSurface(void *)
SDL_UpdateWindowSurface int SDL_UpdateWindowSurface(void *)
SDL_UpdateWindowSurfaceRects int SDL_UpdateWindowSurfaceRects(void *, void *, int)
SDL_DestroyWindowSurface int SDL_DestroyWindowSurface(void *)
SDL_SetWindowGrab void SDL_SetWindowGrab(void *, int)
SDL_SetWindowKeyboardGrab void SDL_SetWindowKeyboardGrab(void *, int)
SDL_SetWindowMouseGrab void SDL_SetWindowMouseGrab(void *, int)
SDL_GetWindowGrab int SDL_GetWindowGrab(void *)
SDL_GetWindowKeyboardGrab int SDL_GetWindowKeyboardGrab(void *)
SDL_GetWindowMouseGrab int SDL_GetWindowMouseGrab(void *)
SDL_GetGrabbedWindow void * SDL_GetGrabbedWindow()
SDL_SetWindowMouseRect int SDL_SetWindowMouseRect(void *, void *)
SDL_GetWindowMouseRect void * SDL_GetWindowMouseRect(void *)
SDL_SetWindowBrightness int SDL_SetWindowBrightness(void *, float)
SDL_GetWindowBrightness float SDL_GetWindowBrightness(void *)
SDL_SetWindowOpacity int SDL_SetWindowOpacity(void *, float)
SDL_GetWindowOpacity int SDL_GetWindowOpacity(void *, float *)
SDL_SetWindowModalFor int SDL_SetWindowModalFor(void *, void *)
SDL_SetWindowInputFocus int SDL_SetWindowInputFocus(void *)
SDL_SetWindowGammaRamp int SDL_SetWindowGammaRamp(void *, unsigned short *, unsigned short *, unsigned short *)
SDL_GetWindowGammaRamp int SDL_GetWindowGammaRamp(void *, unsigned short *, unsigned short *, unsigned short *)
SDL_SetWindowHitTest int SDL_SetWindowHitTest(void *, void *, void *)
SDL_FlashWindow int SDL_FlashWindow(void *, int)
SDL_DestroyWindow void SDL_DestroyWindow(void *)
SDL_IsScreenSaverEnabled int SDL_IsScreenSaverEnabled()
SDL_EnableScreenSaver void SDL_EnableScreenSaver()
SDL_DisableScreenSaver void SDL_DisableScreenSaver()
SDL_GL_LoadLibrary int SDL_GL_LoadLibrary(char *)
SDL_GL_GetProcAddress void * SDL_GL_GetProcAddress(char *)
SDL_GL_UnloadLibrary void SDL_GL_UnloadLibrary()
SDL_GL_ExtensionSupported int SDL_GL_ExtensionSupported(char *)
SDL_GL_ResetAttributes void SDL_GL_ResetAttributes()
SDL_GL_SetAttribute int SDL_GL_SetAttribute(int, int)
SDL_GL_GetAttribute int SDL_GL_GetAttribute(int, int *)
SDL_GL_CreateContext void * SDL_GL_CreateContext(void *)
SDL_GL_MakeCurrent int SDL_GL_MakeCurrent(void *, void *)
SDL_GL_GetCurrentWindow void * SDL_GL_GetCurrentWindow()
SDL_GL_GetCurrentContext void * SDL_GL_GetCurrentContext()
SDL_GL_GetDrawableSize void SDL_GL_GetDrawableSize(void *, int *, int *)
SDL_GL_SetSwapInterval int SDL_GL_SetSwapInterval(int)
SDL_GL_GetSwapInterval int SDL_GL_GetSwapInterval()
SDL_GL_SwapWindow void SDL_GL_SwapWindow(void *)
SDL_GL_DeleteContext void SDL_GL_DeleteContext(void *)
SDL_GetKeyboardFocus void * SDL_GetKeyboardFocus()
SDL_GetKeyboardState unsigned char * SDL_GetKeyboardState(int *)
SDL_ResetKeyboard void SDL_ResetKeyboard()
SDL_GetModState int SDL_GetModState()
SDL_SetModState void SDL_SetModState(int)
SDL_GetKeyFromScancode int SDL_GetKeyFromScancode(int)
SDL_GetScancodeFromKey int SDL_GetScancodeFromKey(int)
SDL_GetScancodeName string SDL_GetScancodeName(int)
SDL_GetScancodeFromName int SDL_GetScancodeFromName(char *)
SDL_GetKeyName string SDL_GetKeyName(int)
SDL_GetKeyFromName int SDL_GetKeyFromName(char *)
SDL_StartTextInput void SDL_StartTextInput()
SDL_IsTextInputActive int SDL_IsTextInputActive()
SDL_StopTextInput void SDL_StopTextInput()
SDL_ClearComposition void SDL_ClearComposition()
SDL_IsTextInputShown int SDL_IsTextInputShown()
SDL_SetTextInputRect void SDL_SetTextInputRect(void *)
SDL_HasScreenKeyboardSupport int SDL_HasScreenKeyboardSupport()
SDL_IsScreenKeyboardShown int SDL_IsScreenKeyboardShown(void *)
SDL_GetMouseFocus void * SDL_GetMouseFocus()
SDL_GetMouseState unsigned int SDL_GetMouseState(int *, int *)
SDL_GetGlobalMouseState unsigned int SDL_GetGlobalMouseState(int *, int *)
SDL_GetRelativeMouseState unsigned int SDL_GetRelativeMouseState(int *, int *)
SDL_WarpMouseInWindow void SDL_WarpMouseInWindow(void *, int, int)
SDL_WarpMouseGlobal int SDL_WarpMouseGlobal(int, int)
SDL_SetRelativeMouseMode int SDL_SetRelativeMouseMode(int)
SDL_CaptureMouse int SDL_CaptureMouse(int)
SDL_GetRelativeMouseMode int SDL_GetRelativeMouseMode()
SDL_CreateCursor void * SDL_CreateCursor(unsigned char *, unsigned char *, int, int, int, int)
SDL_CreateColorCursor void * SDL_CreateColorCursor(void *, int, int)
SDL_CreateSystemCursor void * SDL_CreateSystemCursor(int)
SDL_SetCursor void SDL_SetCursor(void *)
SDL_GetCursor void * SDL_GetCursor()
SDL_GetDefaultCursor void * SDL_GetDefaultCursor()
SDL_FreeCursor void SDL_FreeCursor(void *)
SDL_ShowCursor int SDL_ShowCursor(int)
SDL_LockJoysticks void SDL_LockJoysticks()
SDL_UnlockJoysticks void SDL_UnlockJoysticks()
SDL_NumJoysticks int SDL_NumJoysticks()
SDL_JoystickNameForIndex string SDL_JoystickNameForIndex(int)
SDL_JoystickPathForIndex string SDL_JoystickPathForIndex(int)
SDL_JoystickGetDevicePlayerIndex int SDL_JoystickGetDevicePlayerIndex(int)
SDL_JoystickGetDeviceVendor unsigned short SDL_JoystickGetDeviceVendor(int)
SDL_JoystickGetDeviceProduct unsigned short SDL_JoystickGetDeviceProduct(int)
SDL_JoystickGetDeviceProductVersion unsigned short SDL_JoystickGetDeviceProductVersion(int)
SDL_JoystickGetDeviceType int SDL_JoystickGetDeviceType(int)
SDL_JoystickGetDeviceInstanceID int SDL_JoystickGetDeviceInstanceID(int)
SDL_JoystickOpen void * SDL_JoystickOpen(int)
SDL_JoystickFromInstanceID void * SDL_JoystickFromInstanceID(int)
SDL_JoystickFromPlayerIndex void * SDL_JoystickFromPlayerIndex(int)
SDL_JoystickAttachVirtual int SDL_JoystickAttachVirtual(int, int, int, int)
SDL_JoystickAttachVirtualEx int SDL_JoystickAttachVirtualEx(void *)
SDL_JoystickDetachVirtual int SDL_JoystickDetachVirtual(int)
SDL_JoystickIsVirtual int SDL_JoystickIsVirtual(int)
SDL_JoystickSetVirtualAxis int SDL_JoystickSetVirtualAxis(void *, int, short)
SDL_JoystickSetVirtualButton int SDL_JoystickSetVirtualButton(void *, int, unsigned char)
SDL_JoystickSetVirtualHat int SDL_JoystickSetVirtualHat(void *, int, unsigned char)
SDL_JoystickName string SDL_JoystickName(void *)
SDL_JoystickPath string SDL_JoystickPath(void *)
SDL_JoystickGetPlayerIndex int SDL_JoystickGetPlayerIndex(void *)
SDL_JoystickSetPlayerIndex void SDL_JoystickSetPlayerIndex(void *, int)
SDL_JoystickGetVendor unsigned short SDL_JoystickGetVendor(void *)
SDL_JoystickGetProduct unsigned short SDL_JoystickGetProduct(void *)
SDL_JoystickGetProductVersion unsigned short SDL_JoystickGetProductVersion(void *)
SDL_JoystickGetFirmwareVersion unsigned short SDL_JoystickGetFirmwareVersion(void *)
SDL_JoystickGetSerial string SDL_JoystickGetSerial(void *)
SDL_JoystickGetType int SDL_JoystickGetType(void *)
SDL_JoystickGetAttached int SDL_JoystickGetAttached(void *)
SDL_JoystickInstanceID int SDL_JoystickInstanceID(void *)
SDL_JoystickNumAxes int SDL_JoystickNumAxes(void *)
SDL_JoystickNumBalls int SDL_JoystickNumBalls(void *)
SDL_JoystickNumHats int SDL_JoystickNumHats(void *)
SDL_JoystickNumButtons int SDL_JoystickNumButtons(void *)
SDL_JoystickUpdate void SDL_JoystickUpdate()
SDL_JoystickEventState int SDL_JoystickEventState(int)
SDL_JoystickGetAxis short SDL_JoystickGetAxis(void *, int)
SDL_JoystickGetAxisInitialState int SDL_JoystickGetAxisInitialState(void *, int, short *)
SDL_JoystickGetHat unsigned char SDL_JoystickGetHat(void *, int)
SDL_JoystickGetBall int SDL_JoystickGetBall(void *, int, int *, int *)
SDL_JoystickGetButton unsigned char SDL_JoystickGetButton(void *, int)
SDL_JoystickRumble int SDL_JoystickRumble(void *, unsigned short, unsigned short, unsigned int)
SDL_JoystickRumbleTriggers int SDL_JoystickRumbleTriggers(void *, unsigned short, unsigned short, unsigned int)
SDL_JoystickHasLED int SDL_JoystickHasLED(void *)
SDL_JoystickHasRumble int SDL_JoystickHasRumble(void *)
SDL_JoystickHasRumbleTriggers int SDL_JoystickHasRumbleTriggers(void *)
SDL_JoystickSetLED int SDL_JoystickSetLED(void *, unsigned char, unsigned char, unsigned char)
SDL_JoystickSendEffect int SDL_JoystickSendEffect(void *, void *, int)
SDL_JoystickClose void SDL_JoystickClose(void *)
SDL_JoystickCurrentPowerLevel int SDL_JoystickCurrentPowerLevel(void *)
SDL_LockSensors void SDL_LockSensors()
SDL_UnlockSensors void SDL_UnlockSensors()
SDL_NumSensors int SDL_NumSensors()
SDL_SensorGetDeviceName string SDL_SensorGetDeviceName(int)
SDL_SensorGetDeviceType int SDL_SensorGetDeviceType(int)
SDL_SensorGetDeviceNonPortableType int SDL_SensorGetDeviceNonPortableType(int)
SDL_SensorGetDeviceInstanceID int SDL_SensorGetDeviceInstanceID(int)
SDL_SensorOpen void * SDL_SensorOpen(int)
SDL_SensorFromInstanceID void * SDL_SensorFromInstanceID(int)
SDL_SensorGetName string SDL_SensorGetName(void *)
SDL_SensorGetType int SDL_SensorGetType(void *)
SDL_SensorGetNonPortableType int SDL_SensorGetNonPortableType(void *)
SDL_SensorGetInstanceID int SDL_SensorGetInstanceID(void *)
SDL_SensorGetData int SDL_SensorGetData(void *, float *, int)
SDL_SensorGetDataWithTimestamp int SDL_SensorGetDataWithTimestamp(void *, unsigned long long *, float *, int)
SDL_SensorClose void SDL_SensorClose(void *)
SDL_SensorUpdate void SDL_SensorUpdate()
SDL_GameControllerAddMappingsFromRW int SDL_GameControllerAddMappingsFromRW(void *, int)
SDL_GameControllerAddMapping int SDL_GameControllerAddMapping(char *)
SDL_GameControllerNumMappings int SDL_GameControllerNumMappings()
SDL_GameControllerMappingForIndex char * SDL_GameControllerMappingForIndex(int)
SDL_GameControllerMapping char * SDL_GameControllerMapping(void *)
SDL_IsGameController int SDL_IsGameController(int)
SDL_GameControllerNameForIndex string SDL_GameControllerNameForIndex(int)
SDL_GameControllerPathForIndex string SDL_GameControllerPathForIndex(int)
SDL_GameControllerTypeForIndex int SDL_GameControllerTypeForIndex(int)
SDL_GameControllerMappingForDeviceIndex char * SDL_GameControllerMappingForDeviceIndex(int)
SDL_GameControllerOpen void * SDL_GameControllerOpen(int)
SDL_GameControllerFromInstanceID void * SDL_GameControllerFromInstanceID(int)
SDL_GameControllerFromPlayerIndex void * SDL_GameControllerFromPlayerIndex(int)
SDL_GameControllerName string SDL_GameControllerName(void *)
SDL_GameControllerPath string SDL_GameControllerPath(void *)
SDL_GameControllerGetType int SDL_GameControllerGetType(void *)
SDL_GameControllerGetPlayerIndex int SDL_GameControllerGetPlayerIndex(void *)
SDL_GameControllerSetPlayerIndex void SDL_GameControllerSetPlayerIndex(void *, int)
SDL_GameControllerGetVendor unsigned short SDL_GameControllerGetVendor(void *)
SDL_GameControllerGetProduct unsigned short SDL_GameControllerGetProduct(void *)
SDL_GameControllerGetProductVersion unsigned short SDL_GameControllerGetProductVersion(void *)
SDL_GameControllerGetFirmwareVersion unsigned short SDL_GameControllerGetFirmwareVersion(void *)
SDL_GameControllerGetSerial string SDL_GameControllerGetSerial(void *)
SDL_GameControllerGetSteamHandle unsigned long long SDL_GameControllerGetSteamHandle(void *)
SDL_GameControllerGetAttached int SDL_GameControllerGetAttached(void *)
SDL_GameControllerGetJoystick void * SDL_GameControllerGetJoystick(void *)
SDL_GameControllerEventState int SDL_GameControllerEventState(int)
SDL_GameControllerUpdate void SDL_GameControllerUpdate()
SDL_GameControllerGetAxisFromString int SDL_GameControllerGetAxisFromString(char *)
SDL_GameControllerGetStringForAxis string SDL_GameControllerGetStringForAxis(int)
SDL_GameControllerHasAxis int SDL_GameControllerHasAxis(void *, int)
SDL_GameControllerGetAxis short SDL_GameControllerGetAxis(void *, int)
SDL_GameControllerGetButtonFromString int SDL_GameControllerGetButtonFromString(char *)
SDL_GameControllerGetStringForButton string SDL_GameControllerGetStringForButton(int)
SDL_GameControllerHasButton int SDL_GameControllerHasButton(void *, int)
SDL_GameControllerGetButton unsigned char SDL_GameControllerGetButton(void *, int)
SDL_GameControllerGetNumTouchpads int SDL_GameControllerGetNumTouchpads(void *)
SDL_GameControllerGetNumTouchpadFingers int SDL_GameControllerGetNumTouchpadFingers(void *, int)
SDL_GameControllerGetTouchpadFinger int SDL_GameControllerGetTouchpadFinger(void *, int, int, unsigned char *, float *, float *, float *)
SDL_GameControllerHasSensor int SDL_GameControllerHasSensor(void *, int)
SDL_GameControllerSetSensorEnabled int SDL_GameControllerSetSensorEnabled(void *, int, int)
SDL_GameControllerIsSensorEnabled int SDL_GameControllerIsSensorEnabled(void *, int)
SDL_GameControllerGetSensorDataRate float SDL_GameControllerGetSensorDataRate(void *, int)
SDL_GameControllerGetSensorData int SDL_GameControllerGetSensorData(void *, int, float *, int)
SDL_GameControllerGetSensorDataWithTimestamp int SDL_GameControllerGetSensorDataWithTimestamp(void *, int, unsigned long long *, float *, int)
SDL_GameControllerRumble int SDL_GameControllerRumble(void *, unsigned short, unsigned short, unsigned int)
SDL_GameControllerRumbleTriggers int SDL_GameControllerRumbleTriggers(void *, unsigned short, unsigned short, unsigned int)
SDL_GameControllerHasLED int SDL_GameControllerHasLED(void *)
SDL_GameControllerHasRumble int SDL_GameControllerHasRumble(void *)
SDL_GameControllerHasRumbleTriggers int SDL_GameControllerHasRumbleTriggers(void *)
SDL_GameControllerSetLED int SDL_GameControllerSetLED(void *, unsigned char, unsigned char, unsigned char)
SDL_GameControllerSendEffect int SDL_GameControllerSendEffect(void *, void *, int)
SDL_GameControllerClose void SDL_GameControllerClose(void *)
SDL_GameControllerGetAppleSFSymbolsNameForButton string SDL_GameControllerGetAppleSFSymbolsNameForButton(void *, int)
SDL_GameControllerGetAppleSFSymbolsNameForAxis string SDL_GameControllerGetAppleSFSymbolsNameForAxis(void *, int)
SDL_GetNumTouchDevices int SDL_GetNumTouchDevices()
SDL_GetTouchDevice long long SDL_GetTouchDevice(int)
SDL_GetTouchName string SDL_GetTouchName(int)
SDL_GetTouchDeviceType int SDL_GetTouchDeviceType(long long)
SDL_GetNumTouchFingers int SDL_GetNumTouchFingers(long long)
SDL_GetTouchFinger void * SDL_GetTouchFinger(long long, int)
SDL_RecordGesture int SDL_RecordGesture(long long)
SDL_SaveAllDollarTemplates int SDL_SaveAllDollarTemplates(void *)
SDL_SaveDollarTemplate int SDL_SaveDollarTemplate(long long, void *)
SDL_LoadDollarTemplates int SDL_LoadDollarTemplates(long long, void *)
SDL_PumpEvents void SDL_PumpEvents()
SDL_PeepEvents int SDL_PeepEvents(void *, int, int, unsigned int, unsigned int)
SDL_HasEvent int SDL_HasEvent(unsigned int)
SDL_HasEvents int SDL_HasEvents(unsigned int, unsigned int)
SDL_FlushEvent void SDL_FlushEvent(unsigned int)
SDL_FlushEvents void SDL_FlushEvents(unsigned int, unsigned int)
SDL_PollEvent int SDL_PollEvent(void *)
SDL_WaitEvent int SDL_WaitEvent(void *)
SDL_WaitEventTimeout int SDL_WaitEventTimeout(void *, int)
SDL_PushEvent int SDL_PushEvent(void *)
SDL_SetEventFilter void SDL_SetEventFilter(void *, void *)
SDL_GetEventFilter int SDL_GetEventFilter(void *, unsigned int *)
SDL_AddEventWatch void SDL_AddEventWatch(void *, void *)
SDL_DelEventWatch void SDL_DelEventWatch(void *, void *)
SDL_FilterEvents void SDL_FilterEvents(void *, void *)
SDL_EventState unsigned char SDL_EventState(unsigned int, int)
SDL_RegisterEvents unsigned int SDL_RegisterEvents(int)
SDL_GetBasePath char * SDL_GetBasePath()
SDL_GetPrefPath char * SDL_GetPrefPath(char *, char *)
SDL_NumHaptics int SDL_NumHaptics()
SDL_HapticName string SDL_HapticName(int)
SDL_HapticOpen void * SDL_HapticOpen(int)
SDL_HapticOpened int SDL_HapticOpened(int)
SDL_HapticIndex int SDL_HapticIndex(void *)
SDL_MouseIsHaptic int SDL_MouseIsHaptic()
SDL_HapticOpenFromMouse void * SDL_HapticOpenFromMouse()
SDL_JoystickIsHaptic int SDL_JoystickIsHaptic(void *)
SDL_HapticOpenFromJoystick void * SDL_HapticOpenFromJoystick(void *)
SDL_HapticClose void SDL_HapticClose(void *)
SDL_HapticNumEffects int SDL_HapticNumEffects(void *)
SDL_HapticNumEffectsPlaying int SDL_HapticNumEffectsPlaying(void *)
SDL_HapticQuery unsigned int SDL_HapticQuery(void *)
SDL_HapticNumAxes int SDL_HapticNumAxes(void *)
SDL_HapticEffectSupported int SDL_HapticEffectSupported(void *, void *)
SDL_HapticNewEffect int SDL_HapticNewEffect(void *, void *)
SDL_HapticUpdateEffect int SDL_HapticUpdateEffect(void *, int, void *)
SDL_HapticRunEffect int SDL_HapticRunEffect(void *, int, unsigned int)
SDL_HapticStopEffect int SDL_HapticStopEffect(void *, int)
SDL_HapticDestroyEffect void SDL_HapticDestroyEffect(void *, int)
SDL_HapticGetEffectStatus int SDL_HapticGetEffectStatus(void *, int)
SDL_HapticSetGain int SDL_HapticSetGain(void *, int)
SDL_HapticSetAutocenter int SDL_HapticSetAutocenter(void *, int)
SDL_HapticPause int SDL_HapticPause(void *)
SDL_HapticUnpause int SDL_HapticUnpause(void *)
SDL_HapticStopAll int SDL_HapticStopAll(void *)
SDL_HapticRumbleSupported int SDL_HapticRumbleSupported(void *)
SDL_HapticRumbleInit int SDL_HapticRumbleInit(void *)
SDL_HapticRumblePlay int SDL_HapticRumblePlay(void *, float, unsigned int)
SDL_HapticRumbleStop int SDL_HapticRumbleStop(void *)
SDL_hid_init int SDL_hid_init()
SDL_hid_exit int SDL_hid_exit()
SDL_hid_device_change_count unsigned int SDL_hid_device_change_count()
SDL_hid_enumerate void * SDL_hid_enumerate(unsigned short, unsigned short)
SDL_hid_free_enumeration void SDL_hid_free_enumeration(void *)
SDL_hid_open void * SDL_hid_open(unsigned short, unsigned short, int *)
SDL_hid_open_path void * SDL_hid_open_path(char *, int)
SDL_hid_write int SDL_hid_write(void *, unsigned char *, unsigned long)
SDL_hid_read_timeout int SDL_hid_read_timeout(void *, unsigned char *, unsigned long, int)
SDL_hid_read int SDL_hid_read(void *, unsigned char *, unsigned long)
END
  API["SDL2"] << <<'END'
SDL_hid_set_nonblocking int SDL_hid_set_nonblocking(void *, int)
SDL_hid_send_feature_report int SDL_hid_send_feature_report(void *, unsigned char *, unsigned long)
SDL_hid_get_feature_report int SDL_hid_get_feature_report(void *, unsigned char *, unsigned long)
SDL_hid_close void SDL_hid_close(void *)
SDL_hid_get_manufacturer_string int SDL_hid_get_manufacturer_string(void *, int *, unsigned long)
SDL_hid_get_product_string int SDL_hid_get_product_string(void *, int *, unsigned long)
SDL_hid_get_serial_number_string int SDL_hid_get_serial_number_string(void *, int *, unsigned long)
SDL_hid_get_indexed_string int SDL_hid_get_indexed_string(void *, int, int *, unsigned long)
SDL_hid_ble_scan void SDL_hid_ble_scan(int)
SDL_SetHintWithPriority int SDL_SetHintWithPriority(char *, char *, int)
SDL_SetHint int SDL_SetHint(char *, char *)
SDL_ResetHint int SDL_ResetHint(char *)
SDL_ResetHints void SDL_ResetHints()
SDL_GetHint string SDL_GetHint(char *)
SDL_GetHintBoolean int SDL_GetHintBoolean(char *, int)
SDL_AddHintCallback void SDL_AddHintCallback(char *, void *, void *)
SDL_DelHintCallback void SDL_DelHintCallback(char *, void *, void *)
SDL_ClearHints void SDL_ClearHints()
SDL_LoadObject void * SDL_LoadObject(char *)
SDL_LoadFunction void * SDL_LoadFunction(void *, char *)
SDL_UnloadObject void SDL_UnloadObject(void *)
SDL_LogSetAllPriority void SDL_LogSetAllPriority(int)
SDL_LogSetPriority void SDL_LogSetPriority(int, int)
SDL_LogGetPriority int SDL_LogGetPriority(int)
SDL_LogResetPriorities void SDL_LogResetPriorities()
SDL_LogMessageV void SDL_LogMessageV(int, int, char *, void *)
SDL_LogGetOutputFunction void SDL_LogGetOutputFunction(void *, unsigned int *)
SDL_LogSetOutputFunction void SDL_LogSetOutputFunction(void *, void *)
SDL_ShowMessageBox int SDL_ShowMessageBox(void *, int *)
SDL_ShowSimpleMessageBox int SDL_ShowSimpleMessageBox(unsigned int, char *, char *, void *)
SDL_Metal_CreateView void * SDL_Metal_CreateView(void *)
SDL_Metal_DestroyView void SDL_Metal_DestroyView(void *)
SDL_Metal_GetLayer void * SDL_Metal_GetLayer(void *)
SDL_Metal_GetDrawableSize void SDL_Metal_GetDrawableSize(void *, int *, int *)
SDL_GetPowerInfo int SDL_GetPowerInfo(int *, int *)
SDL_GetNumRenderDrivers int SDL_GetNumRenderDrivers()
SDL_GetRenderDriverInfo int SDL_GetRenderDriverInfo(int, void *)
SDL_CreateWindowAndRenderer int SDL_CreateWindowAndRenderer(int, int, unsigned int, unsigned int *, unsigned int *)
SDL_CreateRenderer void * SDL_CreateRenderer(void *, int, unsigned int)
SDL_CreateSoftwareRenderer void * SDL_CreateSoftwareRenderer(void *)
SDL_GetRenderer void * SDL_GetRenderer(void *)
SDL_RenderGetWindow void * SDL_RenderGetWindow(void *)
SDL_GetRendererInfo int SDL_GetRendererInfo(void *, void *)
SDL_GetRendererOutputSize int SDL_GetRendererOutputSize(void *, int *, int *)
SDL_CreateTexture void * SDL_CreateTexture(void *, unsigned int, int, int, int)
SDL_CreateTextureFromSurface void * SDL_CreateTextureFromSurface(void *, void *)
SDL_QueryTexture int SDL_QueryTexture(void *, unsigned int *, int *, int *, int *)
SDL_SetTextureColorMod int SDL_SetTextureColorMod(void *, unsigned char, unsigned char, unsigned char)
SDL_GetTextureColorMod int SDL_GetTextureColorMod(void *, unsigned char *, unsigned char *, unsigned char *)
SDL_SetTextureAlphaMod int SDL_SetTextureAlphaMod(void *, unsigned char)
SDL_GetTextureAlphaMod int SDL_GetTextureAlphaMod(void *, unsigned char *)
SDL_SetTextureBlendMode int SDL_SetTextureBlendMode(void *, int)
SDL_GetTextureBlendMode int SDL_GetTextureBlendMode(void *, int)
SDL_SetTextureScaleMode int SDL_SetTextureScaleMode(void *, int)
SDL_GetTextureScaleMode int SDL_GetTextureScaleMode(void *, int)
SDL_SetTextureUserData int SDL_SetTextureUserData(void *, void *)
SDL_GetTextureUserData void * SDL_GetTextureUserData(void *)
SDL_UpdateTexture int SDL_UpdateTexture(void *, void *, void *, int)
SDL_UpdateYUVTexture int SDL_UpdateYUVTexture(void *, void *, unsigned char *, int, unsigned char *, int, unsigned char *, int)
SDL_UpdateNVTexture int SDL_UpdateNVTexture(void *, void *, unsigned char *, int, unsigned char *, int)
SDL_LockTexture int SDL_LockTexture(void *, void *, unsigned int *, int *)
SDL_LockTextureToSurface int SDL_LockTextureToSurface(void *, void *, unsigned int *)
SDL_UnlockTexture void SDL_UnlockTexture(void *)
SDL_RenderTargetSupported int SDL_RenderTargetSupported(void *)
SDL_SetRenderTarget int SDL_SetRenderTarget(void *, void *)
SDL_GetRenderTarget void * SDL_GetRenderTarget(void *)
SDL_RenderSetLogicalSize int SDL_RenderSetLogicalSize(void *, int, int)
SDL_RenderGetLogicalSize void SDL_RenderGetLogicalSize(void *, int *, int *)
SDL_RenderSetIntegerScale int SDL_RenderSetIntegerScale(void *, int)
SDL_RenderGetIntegerScale int SDL_RenderGetIntegerScale(void *)
SDL_RenderSetViewport int SDL_RenderSetViewport(void *, void *)
SDL_RenderGetViewport void SDL_RenderGetViewport(void *, void *)
SDL_RenderSetClipRect int SDL_RenderSetClipRect(void *, void *)
SDL_RenderGetClipRect void SDL_RenderGetClipRect(void *, void *)
SDL_RenderIsClipEnabled int SDL_RenderIsClipEnabled(void *)
SDL_RenderSetScale int SDL_RenderSetScale(void *, float, float)
SDL_RenderGetScale void SDL_RenderGetScale(void *, float *, float *)
SDL_RenderWindowToLogical void SDL_RenderWindowToLogical(void *, int, int, float *, float *)
SDL_RenderLogicalToWindow void SDL_RenderLogicalToWindow(void *, float, float, int *, int *)
SDL_SetRenderDrawColor int SDL_SetRenderDrawColor(void *, unsigned char, unsigned char, unsigned char, unsigned char)
SDL_GetRenderDrawColor int SDL_GetRenderDrawColor(void *, unsigned char *, unsigned char *, unsigned char *, unsigned char *)
SDL_SetRenderDrawBlendMode int SDL_SetRenderDrawBlendMode(void *, int)
SDL_GetRenderDrawBlendMode int SDL_GetRenderDrawBlendMode(void *, int)
SDL_RenderClear int SDL_RenderClear(void *)
SDL_RenderDrawPoint int SDL_RenderDrawPoint(void *, int, int)
SDL_RenderDrawPoints int SDL_RenderDrawPoints(void *, void *, int)
SDL_RenderDrawLine int SDL_RenderDrawLine(void *, int, int, int, int)
SDL_RenderDrawLines int SDL_RenderDrawLines(void *, void *, int)
SDL_RenderDrawRect int SDL_RenderDrawRect(void *, void *)
SDL_RenderDrawRects int SDL_RenderDrawRects(void *, void *, int)
SDL_RenderFillRect int SDL_RenderFillRect(void *, void *)
SDL_RenderFillRects int SDL_RenderFillRects(void *, void *, int)
SDL_RenderCopy int SDL_RenderCopy(void *, void *, void *, void *)
SDL_RenderCopyEx int SDL_RenderCopyEx(void *, void *, void *, void *, double, void *, int)
SDL_RenderDrawPointF int SDL_RenderDrawPointF(void *, float, float)
SDL_RenderDrawPointsF int SDL_RenderDrawPointsF(void *, void *, int)
SDL_RenderDrawLineF int SDL_RenderDrawLineF(void *, float, float, float, float)
SDL_RenderDrawLinesF int SDL_RenderDrawLinesF(void *, void *, int)
SDL_RenderDrawRectF int SDL_RenderDrawRectF(void *, void *)
SDL_RenderDrawRectsF int SDL_RenderDrawRectsF(void *, void *, int)
SDL_RenderFillRectF int SDL_RenderFillRectF(void *, void *)
SDL_RenderFillRectsF int SDL_RenderFillRectsF(void *, void *, int)
SDL_RenderCopyF int SDL_RenderCopyF(void *, void *, void *, void *)
SDL_RenderCopyExF int SDL_RenderCopyExF(void *, void *, void *, void *, double, void *, int)
SDL_RenderGeometry int SDL_RenderGeometry(void *, void *, void *, int, int *, int)
SDL_RenderGeometryRaw int SDL_RenderGeometryRaw(void *, void *, float *, int, void *, int, float *, int, int, void *, int, int)
SDL_RenderReadPixels int SDL_RenderReadPixels(void *, void *, unsigned int, void *, int)
SDL_RenderPresent void SDL_RenderPresent(void *)
SDL_DestroyTexture void SDL_DestroyTexture(void *)
SDL_DestroyRenderer void SDL_DestroyRenderer(void *)
SDL_RenderFlush int SDL_RenderFlush(void *)
SDL_GL_BindTexture int SDL_GL_BindTexture(void *, float *, float *)
SDL_GL_UnbindTexture int SDL_GL_UnbindTexture(void *)
SDL_RenderGetMetalLayer void * SDL_RenderGetMetalLayer(void *)
SDL_RenderGetMetalCommandEncoder void * SDL_RenderGetMetalCommandEncoder(void *)
SDL_RenderSetVSync int SDL_RenderSetVSync(void *, int)
SDL_CreateShapedWindow void * SDL_CreateShapedWindow(char *, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int)
SDL_IsShapedWindow int SDL_IsShapedWindow(void *)
SDL_SetWindowShape int SDL_SetWindowShape(void *, void *, void *)
SDL_GetShapedWindowMode int SDL_GetShapedWindowMode(void *, void *)
SDL_IsTablet int SDL_IsTablet()
SDL_OnApplicationWillTerminate void SDL_OnApplicationWillTerminate()
SDL_OnApplicationDidReceiveMemoryWarning void SDL_OnApplicationDidReceiveMemoryWarning()
SDL_OnApplicationWillResignActive void SDL_OnApplicationWillResignActive()
SDL_OnApplicationDidEnterBackground void SDL_OnApplicationDidEnterBackground()
SDL_OnApplicationWillEnterForeground void SDL_OnApplicationWillEnterForeground()
SDL_OnApplicationDidBecomeActive void SDL_OnApplicationDidBecomeActive()
SDL_GetTicks unsigned int SDL_GetTicks()
SDL_GetTicks64 unsigned long long SDL_GetTicks64()
SDL_GetPerformanceCounter unsigned long long SDL_GetPerformanceCounter()
SDL_GetPerformanceFrequency unsigned long long SDL_GetPerformanceFrequency()
SDL_Delay void SDL_Delay(unsigned int)
SDL_AddTimer int SDL_AddTimer(unsigned int, void *, void *)
SDL_RemoveTimer int SDL_RemoveTimer(int)
SDL_GetVersion void SDL_GetVersion(void *)
SDL_GetRevision string SDL_GetRevision()
SDL_GetRevisionNumber int SDL_GetRevisionNumber()
SDL_GetPreferredLocales void * SDL_GetPreferredLocales()
SDL_OpenURL int SDL_OpenURL(char *)
SDL_Init int SDL_Init(unsigned int)
SDL_InitSubSystem int SDL_InitSubSystem(unsigned int)
SDL_QuitSubSystem void SDL_QuitSubSystem(unsigned int)
SDL_WasInit unsigned int SDL_WasInit(unsigned int)
SDL_Quit void SDL_Quit()
SDL_GetWindowWMInfo int SDL_GetWindowWMInfo(void *, void *)
SDL_FALSE 0
SDL_TRUE 1
SDL_ASSERTION_RETRY 0
SDL_ASSERTION_BREAK 1
SDL_ASSERTION_ABORT 2
SDL_ASSERTION_IGNORE 3
SDL_ASSERTION_ALWAYS_IGNORE 4
SDL_ENOMEM 0
SDL_EFREAD 1
SDL_EFWRITE 2
SDL_EFSEEK 3
SDL_UNSUPPORTED 4
SDL_LASTERROR 5
SDL_THREAD_PRIORITY_LOW 0
SDL_THREAD_PRIORITY_NORMAL 1
SDL_THREAD_PRIORITY_HIGH 2
SDL_THREAD_PRIORITY_TIME_CRITICAL 3
SDL_AUDIO_STOPPED 0
SDL_AUDIO_PLAYING 1
SDL_AUDIO_PAUSED 2
SDL_PIXELTYPE_UNKNOWN 0
SDL_PIXELTYPE_INDEX1 1
SDL_PIXELTYPE_INDEX4 2
SDL_PIXELTYPE_INDEX8 3
SDL_PIXELTYPE_PACKED8 4
SDL_PIXELTYPE_PACKED16 5
SDL_PIXELTYPE_PACKED32 6
SDL_PIXELTYPE_ARRAYU8 7
SDL_PIXELTYPE_ARRAYU16 8
SDL_PIXELTYPE_ARRAYU32 9
SDL_PIXELTYPE_ARRAYF16 10
SDL_PIXELTYPE_ARRAYF32 11
SDL_PIXELTYPE_INDEX2 12
SDL_BITMAPORDER_NONE 0
SDL_BITMAPORDER_4321 1
SDL_BITMAPORDER_1234 2
SDL_PACKEDORDER_NONE 0
SDL_PACKEDORDER_XRGB 1
SDL_PACKEDORDER_RGBX 2
SDL_PACKEDORDER_ARGB 3
SDL_PACKEDORDER_RGBA 4
SDL_PACKEDORDER_XBGR 5
SDL_PACKEDORDER_BGRX 6
SDL_PACKEDORDER_ABGR 7
SDL_PACKEDORDER_BGRA 8
SDL_ARRAYORDER_NONE 0
SDL_ARRAYORDER_RGB 1
SDL_ARRAYORDER_RGBA 2
SDL_ARRAYORDER_ARGB 3
SDL_ARRAYORDER_BGR 4
SDL_ARRAYORDER_BGRA 5
SDL_ARRAYORDER_ABGR 6
SDL_PACKEDLAYOUT_NONE 0
SDL_PACKEDLAYOUT_332 1
SDL_PACKEDLAYOUT_4444 2
SDL_PACKEDLAYOUT_1555 3
SDL_PACKEDLAYOUT_5551 4
SDL_PACKEDLAYOUT_565 5
SDL_PACKEDLAYOUT_8888 6
SDL_PACKEDLAYOUT_2101010 7
SDL_PACKEDLAYOUT_1010102 8
SDL_PIXELFORMAT_UNKNOWN 0
SDL_PIXELFORMAT_INDEX1LSB 286261504
SDL_PIXELFORMAT_INDEX1MSB 287310080
SDL_PIXELFORMAT_INDEX2LSB 470811136
SDL_PIXELFORMAT_INDEX2MSB 471859712
SDL_PIXELFORMAT_INDEX4LSB 303039488
SDL_PIXELFORMAT_INDEX4MSB 304088064
SDL_PIXELFORMAT_INDEX8 318769153
SDL_PIXELFORMAT_RGB332 336660481
SDL_PIXELFORMAT_XRGB4444 353504258
SDL_PIXELFORMAT_RGB444 353504258
SDL_PIXELFORMAT_XBGR4444 357698562
SDL_PIXELFORMAT_BGR444 357698562
SDL_PIXELFORMAT_XRGB1555 353570562
SDL_PIXELFORMAT_RGB555 353570562
SDL_PIXELFORMAT_XBGR1555 357764866
SDL_PIXELFORMAT_BGR555 357764866
SDL_PIXELFORMAT_ARGB4444 355602434
SDL_PIXELFORMAT_RGBA4444 356651010
SDL_PIXELFORMAT_ABGR4444 359796738
SDL_PIXELFORMAT_BGRA4444 360845314
SDL_PIXELFORMAT_ARGB1555 355667970
SDL_PIXELFORMAT_RGBA5551 356782082
SDL_PIXELFORMAT_ABGR1555 359862274
SDL_PIXELFORMAT_BGRA5551 360976386
SDL_PIXELFORMAT_RGB565 353701890
SDL_PIXELFORMAT_BGR565 357896194
SDL_PIXELFORMAT_RGB24 386930691
SDL_PIXELFORMAT_BGR24 390076419
SDL_PIXELFORMAT_XRGB8888 370546692
SDL_PIXELFORMAT_RGB888 370546692
SDL_PIXELFORMAT_RGBX8888 371595268
SDL_PIXELFORMAT_XBGR8888 374740996
SDL_PIXELFORMAT_BGR888 374740996
SDL_PIXELFORMAT_BGRX8888 375789572
SDL_PIXELFORMAT_ARGB8888 372645892
SDL_PIXELFORMAT_RGBA8888 373694468
SDL_PIXELFORMAT_ABGR8888 376840196
SDL_PIXELFORMAT_BGRA8888 377888772
SDL_PIXELFORMAT_ARGB2101010 372711428
SDL_PIXELFORMAT_RGBA32 376840196
SDL_PIXELFORMAT_ARGB32 377888772
SDL_PIXELFORMAT_BGRA32 372645892
SDL_PIXELFORMAT_ABGR32 373694468
SDL_PIXELFORMAT_RGBX32 374740996
SDL_PIXELFORMAT_XRGB32 375789572
SDL_PIXELFORMAT_BGRX32 370546692
SDL_PIXELFORMAT_XBGR32 371595268
SDL_PIXELFORMAT_YV12 842094169
SDL_PIXELFORMAT_IYUV 1448433993
SDL_PIXELFORMAT_YUY2 844715353
SDL_PIXELFORMAT_UYVY 1498831189
SDL_PIXELFORMAT_YVYU 1431918169
SDL_PIXELFORMAT_NV12 842094158
SDL_PIXELFORMAT_NV21 825382478
SDL_PIXELFORMAT_EXTERNAL_OES 542328143
SDL_BLENDMODE_NONE 0
SDL_BLENDMODE_BLEND 1
SDL_BLENDMODE_ADD 2
SDL_BLENDMODE_MOD 4
SDL_BLENDMODE_MUL 8
SDL_BLENDMODE_INVALID 2147483647
SDL_BLENDOPERATION_ADD 1
SDL_BLENDOPERATION_SUBTRACT 2
SDL_BLENDOPERATION_REV_SUBTRACT 3
SDL_BLENDOPERATION_MINIMUM 4
SDL_BLENDOPERATION_MAXIMUM 5
SDL_BLENDFACTOR_ZERO 1
SDL_BLENDFACTOR_ONE 2
SDL_BLENDFACTOR_SRC_COLOR 3
SDL_BLENDFACTOR_ONE_MINUS_SRC_COLOR 4
SDL_BLENDFACTOR_SRC_ALPHA 5
SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA 6
SDL_BLENDFACTOR_DST_COLOR 7
SDL_BLENDFACTOR_ONE_MINUS_DST_COLOR 8
SDL_BLENDFACTOR_DST_ALPHA 9
SDL_BLENDFACTOR_ONE_MINUS_DST_ALPHA 10
SDL_YUV_CONVERSION_JPEG 0
SDL_YUV_CONVERSION_BT601 1
SDL_YUV_CONVERSION_BT709 2
SDL_YUV_CONVERSION_AUTOMATIC 3
SDL_WINDOW_FULLSCREEN 1
SDL_WINDOW_OPENGL 2
SDL_WINDOW_SHOWN 4
SDL_WINDOW_HIDDEN 8
SDL_WINDOW_BORDERLESS 16
SDL_WINDOW_RESIZABLE 32
SDL_WINDOW_MINIMIZED 64
SDL_WINDOW_MAXIMIZED 128
SDL_WINDOW_MOUSE_GRABBED 256
SDL_WINDOW_INPUT_FOCUS 512
SDL_WINDOW_MOUSE_FOCUS 1024
SDL_WINDOW_FULLSCREEN_DESKTOP 4097
SDL_WINDOW_FOREIGN 2048
SDL_WINDOW_ALLOW_HIGHDPI 8192
SDL_WINDOW_MOUSE_CAPTURE 16384
SDL_WINDOW_ALWAYS_ON_TOP 32768
SDL_WINDOW_SKIP_TASKBAR 65536
SDL_WINDOW_UTILITY 131072
SDL_WINDOW_TOOLTIP 262144
SDL_WINDOW_POPUP_MENU 524288
SDL_WINDOW_KEYBOARD_GRABBED 1048576
SDL_WINDOW_VULKAN 268435456
SDL_WINDOW_METAL 536870912
SDL_WINDOW_INPUT_GRABBED 256
SDL_WINDOWEVENT_NONE 0
SDL_WINDOWEVENT_SHOWN 1
SDL_WINDOWEVENT_HIDDEN 2
SDL_WINDOWEVENT_EXPOSED 3
SDL_WINDOWEVENT_MOVED 4
SDL_WINDOWEVENT_RESIZED 5
SDL_WINDOWEVENT_SIZE_CHANGED 6
SDL_WINDOWEVENT_MINIMIZED 7
SDL_WINDOWEVENT_MAXIMIZED 8
SDL_WINDOWEVENT_RESTORED 9
SDL_WINDOWEVENT_ENTER 10
SDL_WINDOWEVENT_LEAVE 11
SDL_WINDOWEVENT_FOCUS_GAINED 12
SDL_WINDOWEVENT_FOCUS_LOST 13
SDL_WINDOWEVENT_CLOSE 14
SDL_WINDOWEVENT_TAKE_FOCUS 15
SDL_WINDOWEVENT_HIT_TEST 16
SDL_WINDOWEVENT_ICCPROF_CHANGED 17
SDL_WINDOWEVENT_DISPLAY_CHANGED 18
SDL_DISPLAYEVENT_NONE 0
SDL_DISPLAYEVENT_ORIENTATION 1
SDL_DISPLAYEVENT_CONNECTED 2
SDL_DISPLAYEVENT_DISCONNECTED 3
SDL_DISPLAYEVENT_MOVED 4
SDL_ORIENTATION_UNKNOWN 0
SDL_ORIENTATION_LANDSCAPE 1
SDL_ORIENTATION_LANDSCAPE_FLIPPED 2
SDL_ORIENTATION_PORTRAIT 3
SDL_ORIENTATION_PORTRAIT_FLIPPED 4
SDL_FLASH_CANCEL 0
SDL_FLASH_BRIEFLY 1
SDL_FLASH_UNTIL_FOCUSED 2
SDL_GL_RED_SIZE 0
SDL_GL_GREEN_SIZE 1
SDL_GL_BLUE_SIZE 2
SDL_GL_ALPHA_SIZE 3
SDL_GL_BUFFER_SIZE 4
SDL_GL_DOUBLEBUFFER 5
SDL_GL_DEPTH_SIZE 6
SDL_GL_STENCIL_SIZE 7
SDL_GL_ACCUM_RED_SIZE 8
SDL_GL_ACCUM_GREEN_SIZE 9
SDL_GL_ACCUM_BLUE_SIZE 10
SDL_GL_ACCUM_ALPHA_SIZE 11
SDL_GL_STEREO 12
SDL_GL_MULTISAMPLEBUFFERS 13
SDL_GL_MULTISAMPLESAMPLES 14
SDL_GL_ACCELERATED_VISUAL 15
SDL_GL_RETAINED_BACKING 16
SDL_GL_CONTEXT_MAJOR_VERSION 17
SDL_GL_CONTEXT_MINOR_VERSION 18
SDL_GL_CONTEXT_EGL 19
SDL_GL_CONTEXT_FLAGS 20
SDL_GL_CONTEXT_PROFILE_MASK 21
SDL_GL_SHARE_WITH_CURRENT_CONTEXT 22
SDL_GL_FRAMEBUFFER_SRGB_CAPABLE 23
SDL_GL_CONTEXT_RELEASE_BEHAVIOR 24
SDL_GL_CONTEXT_RESET_NOTIFICATION 25
SDL_GL_CONTEXT_NO_ERROR 26
SDL_GL_FLOATBUFFERS 27
SDL_GL_CONTEXT_PROFILE_CORE 1
SDL_GL_CONTEXT_PROFILE_COMPATIBILITY 2
SDL_GL_CONTEXT_PROFILE_ES 4
SDL_GL_CONTEXT_DEBUG_FLAG 1
SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG 2
SDL_GL_CONTEXT_ROBUST_ACCESS_FLAG 4
SDL_GL_CONTEXT_RESET_ISOLATION_FLAG 8
SDL_GL_CONTEXT_RELEASE_BEHAVIOR_NONE 0
SDL_GL_CONTEXT_RELEASE_BEHAVIOR_FLUSH 1
SDL_GL_CONTEXT_RESET_NO_NOTIFICATION 0
SDL_GL_CONTEXT_RESET_LOSE_CONTEXT 1
SDL_HITTEST_NORMAL 0
SDL_HITTEST_DRAGGABLE 1
SDL_HITTEST_RESIZE_TOPLEFT 2
SDL_HITTEST_RESIZE_TOP 3
SDL_HITTEST_RESIZE_TOPRIGHT 4
SDL_HITTEST_RESIZE_RIGHT 5
SDL_HITTEST_RESIZE_BOTTOMRIGHT 6
SDL_HITTEST_RESIZE_BOTTOM 7
SDL_HITTEST_RESIZE_BOTTOMLEFT 8
SDL_HITTEST_RESIZE_LEFT 9
SDL_SCANCODE_UNKNOWN 0
SDL_SCANCODE_A 4
SDL_SCANCODE_B 5
SDL_SCANCODE_C 6
SDL_SCANCODE_D 7
SDL_SCANCODE_E 8
SDL_SCANCODE_F 9
SDL_SCANCODE_G 10
SDL_SCANCODE_H 11
SDL_SCANCODE_I 12
SDL_SCANCODE_J 13
SDL_SCANCODE_K 14
SDL_SCANCODE_L 15
SDL_SCANCODE_M 16
SDL_SCANCODE_N 17
SDL_SCANCODE_O 18
SDL_SCANCODE_P 19
SDL_SCANCODE_Q 20
SDL_SCANCODE_R 21
SDL_SCANCODE_S 22
SDL_SCANCODE_T 23
SDL_SCANCODE_U 24
SDL_SCANCODE_V 25
SDL_SCANCODE_W 26
SDL_SCANCODE_X 27
SDL_SCANCODE_Y 28
SDL_SCANCODE_Z 29
SDL_SCANCODE_1 30
SDL_SCANCODE_2 31
SDL_SCANCODE_3 32
SDL_SCANCODE_4 33
SDL_SCANCODE_5 34
SDL_SCANCODE_6 35
SDL_SCANCODE_7 36
SDL_SCANCODE_8 37
SDL_SCANCODE_9 38
SDL_SCANCODE_0 39
SDL_SCANCODE_RETURN 40
SDL_SCANCODE_ESCAPE 41
SDL_SCANCODE_BACKSPACE 42
SDL_SCANCODE_TAB 43
SDL_SCANCODE_SPACE 44
SDL_SCANCODE_MINUS 45
SDL_SCANCODE_EQUALS 46
SDL_SCANCODE_LEFTBRACKET 47
SDL_SCANCODE_RIGHTBRACKET 48
SDL_SCANCODE_BACKSLASH 49
SDL_SCANCODE_NONUSHASH 50
SDL_SCANCODE_SEMICOLON 51
SDL_SCANCODE_APOSTROPHE 52
SDL_SCANCODE_GRAVE 53
SDL_SCANCODE_COMMA 54
SDL_SCANCODE_PERIOD 55
SDL_SCANCODE_SLASH 56
SDL_SCANCODE_CAPSLOCK 57
SDL_SCANCODE_F1 58
SDL_SCANCODE_F2 59
SDL_SCANCODE_F3 60
SDL_SCANCODE_F4 61
SDL_SCANCODE_F5 62
SDL_SCANCODE_F6 63
SDL_SCANCODE_F7 64
SDL_SCANCODE_F8 65
SDL_SCANCODE_F9 66
SDL_SCANCODE_F10 67
SDL_SCANCODE_F11 68
SDL_SCANCODE_F12 69
SDL_SCANCODE_PRINTSCREEN 70
SDL_SCANCODE_SCROLLLOCK 71
SDL_SCANCODE_PAUSE 72
SDL_SCANCODE_INSERT 73
SDL_SCANCODE_HOME 74
SDL_SCANCODE_PAGEUP 75
SDL_SCANCODE_DELETE 76
SDL_SCANCODE_END 77
SDL_SCANCODE_PAGEDOWN 78
SDL_SCANCODE_RIGHT 79
SDL_SCANCODE_LEFT 80
SDL_SCANCODE_DOWN 81
SDL_SCANCODE_UP 82
SDL_SCANCODE_NUMLOCKCLEAR 83
SDL_SCANCODE_KP_DIVIDE 84
SDL_SCANCODE_KP_MULTIPLY 85
SDL_SCANCODE_KP_MINUS 86
SDL_SCANCODE_KP_PLUS 87
SDL_SCANCODE_KP_ENTER 88
SDL_SCANCODE_KP_1 89
SDL_SCANCODE_KP_2 90
SDL_SCANCODE_KP_3 91
SDL_SCANCODE_KP_4 92
SDL_SCANCODE_KP_5 93
SDL_SCANCODE_KP_6 94
SDL_SCANCODE_KP_7 95
SDL_SCANCODE_KP_8 96
SDL_SCANCODE_KP_9 97
SDL_SCANCODE_KP_0 98
SDL_SCANCODE_KP_PERIOD 99
SDL_SCANCODE_NONUSBACKSLASH 100
SDL_SCANCODE_APPLICATION 101
SDL_SCANCODE_POWER 102
SDL_SCANCODE_KP_EQUALS 103
SDL_SCANCODE_F13 104
SDL_SCANCODE_F14 105
SDL_SCANCODE_F15 106
SDL_SCANCODE_F16 107
SDL_SCANCODE_F17 108
SDL_SCANCODE_F18 109
SDL_SCANCODE_F19 110
SDL_SCANCODE_F20 111
SDL_SCANCODE_F21 112
SDL_SCANCODE_F22 113
SDL_SCANCODE_F23 114
SDL_SCANCODE_F24 115
SDL_SCANCODE_EXECUTE 116
SDL_SCANCODE_HELP 117
SDL_SCANCODE_MENU 118
SDL_SCANCODE_SELECT 119
SDL_SCANCODE_STOP 120
SDL_SCANCODE_AGAIN 121
SDL_SCANCODE_UNDO 122
SDL_SCANCODE_CUT 123
SDL_SCANCODE_COPY 124
SDL_SCANCODE_PASTE 125
SDL_SCANCODE_FIND 126
SDL_SCANCODE_MUTE 127
SDL_SCANCODE_VOLUMEUP 128
SDL_SCANCODE_VOLUMEDOWN 129
SDL_SCANCODE_KP_COMMA 133
SDL_SCANCODE_KP_EQUALSAS400 134
SDL_SCANCODE_INTERNATIONAL1 135
SDL_SCANCODE_INTERNATIONAL2 136
SDL_SCANCODE_INTERNATIONAL3 137
SDL_SCANCODE_INTERNATIONAL4 138
SDL_SCANCODE_INTERNATIONAL5 139
SDL_SCANCODE_INTERNATIONAL6 140
SDL_SCANCODE_INTERNATIONAL7 141
SDL_SCANCODE_INTERNATIONAL8 142
SDL_SCANCODE_INTERNATIONAL9 143
SDL_SCANCODE_LANG1 144
SDL_SCANCODE_LANG2 145
SDL_SCANCODE_LANG3 146
SDL_SCANCODE_LANG4 147
SDL_SCANCODE_LANG5 148
SDL_SCANCODE_LANG6 149
SDL_SCANCODE_LANG7 150
SDL_SCANCODE_LANG8 151
SDL_SCANCODE_LANG9 152
SDL_SCANCODE_ALTERASE 153
SDL_SCANCODE_SYSREQ 154
SDL_SCANCODE_CANCEL 155
SDL_SCANCODE_CLEAR 156
SDL_SCANCODE_PRIOR 157
END
  API["SDL2"] << <<'END'
SDL_SCANCODE_RETURN2 158
SDL_SCANCODE_SEPARATOR 159
SDL_SCANCODE_OUT 160
SDL_SCANCODE_OPER 161
SDL_SCANCODE_CLEARAGAIN 162
SDL_SCANCODE_CRSEL 163
SDL_SCANCODE_EXSEL 164
SDL_SCANCODE_KP_00 176
SDL_SCANCODE_KP_000 177
SDL_SCANCODE_THOUSANDSSEPARATOR 178
SDL_SCANCODE_DECIMALSEPARATOR 179
SDL_SCANCODE_CURRENCYUNIT 180
SDL_SCANCODE_CURRENCYSUBUNIT 181
SDL_SCANCODE_KP_LEFTPAREN 182
SDL_SCANCODE_KP_RIGHTPAREN 183
SDL_SCANCODE_KP_LEFTBRACE 184
SDL_SCANCODE_KP_RIGHTBRACE 185
SDL_SCANCODE_KP_TAB 186
SDL_SCANCODE_KP_BACKSPACE 187
SDL_SCANCODE_KP_A 188
SDL_SCANCODE_KP_B 189
SDL_SCANCODE_KP_C 190
SDL_SCANCODE_KP_D 191
SDL_SCANCODE_KP_E 192
SDL_SCANCODE_KP_F 193
SDL_SCANCODE_KP_XOR 194
SDL_SCANCODE_KP_POWER 195
SDL_SCANCODE_KP_PERCENT 196
SDL_SCANCODE_KP_LESS 197
SDL_SCANCODE_KP_GREATER 198
SDL_SCANCODE_KP_AMPERSAND 199
SDL_SCANCODE_KP_DBLAMPERSAND 200
SDL_SCANCODE_KP_VERTICALBAR 201
SDL_SCANCODE_KP_DBLVERTICALBAR 202
SDL_SCANCODE_KP_COLON 203
SDL_SCANCODE_KP_HASH 204
SDL_SCANCODE_KP_SPACE 205
SDL_SCANCODE_KP_AT 206
SDL_SCANCODE_KP_EXCLAM 207
SDL_SCANCODE_KP_MEMSTORE 208
SDL_SCANCODE_KP_MEMRECALL 209
SDL_SCANCODE_KP_MEMCLEAR 210
SDL_SCANCODE_KP_MEMADD 211
SDL_SCANCODE_KP_MEMSUBTRACT 212
SDL_SCANCODE_KP_MEMMULTIPLY 213
SDL_SCANCODE_KP_MEMDIVIDE 214
SDL_SCANCODE_KP_PLUSMINUS 215
SDL_SCANCODE_KP_CLEAR 216
SDL_SCANCODE_KP_CLEARENTRY 217
SDL_SCANCODE_KP_BINARY 218
SDL_SCANCODE_KP_OCTAL 219
SDL_SCANCODE_KP_DECIMAL 220
SDL_SCANCODE_KP_HEXADECIMAL 221
SDL_SCANCODE_LCTRL 224
SDL_SCANCODE_LSHIFT 225
SDL_SCANCODE_LALT 226
SDL_SCANCODE_LGUI 227
SDL_SCANCODE_RCTRL 228
SDL_SCANCODE_RSHIFT 229
SDL_SCANCODE_RALT 230
SDL_SCANCODE_RGUI 231
SDL_SCANCODE_MODE 257
SDL_SCANCODE_AUDIONEXT 258
SDL_SCANCODE_AUDIOPREV 259
SDL_SCANCODE_AUDIOSTOP 260
SDL_SCANCODE_AUDIOPLAY 261
SDL_SCANCODE_AUDIOMUTE 262
SDL_SCANCODE_MEDIASELECT 263
SDL_SCANCODE_WWW 264
SDL_SCANCODE_MAIL 265
SDL_SCANCODE_CALCULATOR 266
SDL_SCANCODE_COMPUTER 267
SDL_SCANCODE_AC_SEARCH 268
SDL_SCANCODE_AC_HOME 269
SDL_SCANCODE_AC_BACK 270
SDL_SCANCODE_AC_FORWARD 271
SDL_SCANCODE_AC_STOP 272
SDL_SCANCODE_AC_REFRESH 273
SDL_SCANCODE_AC_BOOKMARKS 274
SDL_SCANCODE_BRIGHTNESSDOWN 275
SDL_SCANCODE_BRIGHTNESSUP 276
SDL_SCANCODE_DISPLAYSWITCH 277
SDL_SCANCODE_KBDILLUMTOGGLE 278
SDL_SCANCODE_KBDILLUMDOWN 279
SDL_SCANCODE_KBDILLUMUP 280
SDL_SCANCODE_EJECT 281
SDL_SCANCODE_SLEEP 282
SDL_SCANCODE_APP1 283
SDL_SCANCODE_APP2 284
SDL_SCANCODE_AUDIOREWIND 285
SDL_SCANCODE_AUDIOFASTFORWARD 286
SDL_SCANCODE_SOFTLEFT 287
SDL_SCANCODE_SOFTRIGHT 288
SDL_SCANCODE_CALL 289
SDL_SCANCODE_ENDCALL 290
SDL_NUM_SCANCODES 512
SDLK_UNKNOWN 0
SDLK_RETURN 13
SDLK_ESCAPE 27
SDLK_BACKSPACE 8
SDLK_TAB 9
SDLK_SPACE 32
SDLK_EXCLAIM 33
SDLK_QUOTEDBL 34
SDLK_HASH 35
SDLK_PERCENT 37
SDLK_DOLLAR 36
SDLK_AMPERSAND 38
SDLK_QUOTE 39
SDLK_LEFTPAREN 40
SDLK_RIGHTPAREN 41
SDLK_ASTERISK 42
SDLK_PLUS 43
SDLK_COMMA 44
SDLK_MINUS 45
SDLK_PERIOD 46
SDLK_SLASH 47
SDLK_0 48
SDLK_1 49
SDLK_2 50
SDLK_3 51
SDLK_4 52
SDLK_5 53
SDLK_6 54
SDLK_7 55
SDLK_8 56
SDLK_9 57
SDLK_COLON 58
SDLK_SEMICOLON 59
SDLK_LESS 60
SDLK_EQUALS 61
SDLK_GREATER 62
SDLK_QUESTION 63
SDLK_AT 64
SDLK_LEFTBRACKET 91
SDLK_BACKSLASH 92
SDLK_RIGHTBRACKET 93
SDLK_CARET 94
SDLK_UNDERSCORE 95
SDLK_BACKQUOTE 96
SDLK_a 97
SDLK_b 98
SDLK_c 99
SDLK_d 100
SDLK_e 101
SDLK_f 102
SDLK_g 103
SDLK_h 104
SDLK_i 105
SDLK_j 106
SDLK_k 107
SDLK_l 108
SDLK_m 109
SDLK_n 110
SDLK_o 111
SDLK_p 112
SDLK_q 113
SDLK_r 114
SDLK_s 115
SDLK_t 116
SDLK_u 117
SDLK_v 118
SDLK_w 119
SDLK_x 120
SDLK_y 121
SDLK_z 122
SDLK_CAPSLOCK 1073741881
SDLK_F1 1073741882
SDLK_F2 1073741883
SDLK_F3 1073741884
SDLK_F4 1073741885
SDLK_F5 1073741886
SDLK_F6 1073741887
SDLK_F7 1073741888
SDLK_F8 1073741889
SDLK_F9 1073741890
SDLK_F10 1073741891
SDLK_F11 1073741892
SDLK_F12 1073741893
SDLK_PRINTSCREEN 1073741894
SDLK_SCROLLLOCK 1073741895
SDLK_PAUSE 1073741896
SDLK_INSERT 1073741897
SDLK_HOME 1073741898
SDLK_PAGEUP 1073741899
SDLK_DELETE 127
SDLK_END 1073741901
SDLK_PAGEDOWN 1073741902
SDLK_RIGHT 1073741903
SDLK_LEFT 1073741904
SDLK_DOWN 1073741905
SDLK_UP 1073741906
SDLK_NUMLOCKCLEAR 1073741907
SDLK_KP_DIVIDE 1073741908
SDLK_KP_MULTIPLY 1073741909
SDLK_KP_MINUS 1073741910
SDLK_KP_PLUS 1073741911
SDLK_KP_ENTER 1073741912
SDLK_KP_1 1073741913
SDLK_KP_2 1073741914
SDLK_KP_3 1073741915
SDLK_KP_4 1073741916
SDLK_KP_5 1073741917
SDLK_KP_6 1073741918
SDLK_KP_7 1073741919
SDLK_KP_8 1073741920
SDLK_KP_9 1073741921
SDLK_KP_0 1073741922
SDLK_KP_PERIOD 1073741923
SDLK_APPLICATION 1073741925
SDLK_POWER 1073741926
SDLK_KP_EQUALS 1073741927
SDLK_F13 1073741928
SDLK_F14 1073741929
SDLK_F15 1073741930
SDLK_F16 1073741931
SDLK_F17 1073741932
SDLK_F18 1073741933
SDLK_F19 1073741934
SDLK_F20 1073741935
SDLK_F21 1073741936
SDLK_F22 1073741937
SDLK_F23 1073741938
SDLK_F24 1073741939
SDLK_EXECUTE 1073741940
SDLK_HELP 1073741941
SDLK_MENU 1073741942
SDLK_SELECT 1073741943
SDLK_STOP 1073741944
SDLK_AGAIN 1073741945
SDLK_UNDO 1073741946
SDLK_CUT 1073741947
SDLK_COPY 1073741948
SDLK_PASTE 1073741949
SDLK_FIND 1073741950
SDLK_MUTE 1073741951
SDLK_VOLUMEUP 1073741952
SDLK_VOLUMEDOWN 1073741953
SDLK_KP_COMMA 1073741957
SDLK_KP_EQUALSAS400 1073741958
SDLK_ALTERASE 1073741977
SDLK_SYSREQ 1073741978
SDLK_CANCEL 1073741979
SDLK_CLEAR 1073741980
SDLK_PRIOR 1073741981
SDLK_RETURN2 1073741982
SDLK_SEPARATOR 1073741983
SDLK_OUT 1073741984
SDLK_OPER 1073741985
SDLK_CLEARAGAIN 1073741986
SDLK_CRSEL 1073741987
SDLK_EXSEL 1073741988
SDLK_KP_00 1073742000
SDLK_KP_000 1073742001
SDLK_THOUSANDSSEPARATOR 1073742002
SDLK_DECIMALSEPARATOR 1073742003
SDLK_CURRENCYUNIT 1073742004
SDLK_CURRENCYSUBUNIT 1073742005
SDLK_KP_LEFTPAREN 1073742006
SDLK_KP_RIGHTPAREN 1073742007
SDLK_KP_LEFTBRACE 1073742008
SDLK_KP_RIGHTBRACE 1073742009
SDLK_KP_TAB 1073742010
SDLK_KP_BACKSPACE 1073742011
SDLK_KP_A 1073742012
SDLK_KP_B 1073742013
SDLK_KP_C 1073742014
SDLK_KP_D 1073742015
SDLK_KP_E 1073742016
SDLK_KP_F 1073742017
SDLK_KP_XOR 1073742018
SDLK_KP_POWER 1073742019
SDLK_KP_PERCENT 1073742020
SDLK_KP_LESS 1073742021
SDLK_KP_GREATER 1073742022
SDLK_KP_AMPERSAND 1073742023
SDLK_KP_DBLAMPERSAND 1073742024
SDLK_KP_VERTICALBAR 1073742025
SDLK_KP_DBLVERTICALBAR 1073742026
SDLK_KP_COLON 1073742027
SDLK_KP_HASH 1073742028
SDLK_KP_SPACE 1073742029
SDLK_KP_AT 1073742030
SDLK_KP_EXCLAM 1073742031
SDLK_KP_MEMSTORE 1073742032
SDLK_KP_MEMRECALL 1073742033
SDLK_KP_MEMCLEAR 1073742034
SDLK_KP_MEMADD 1073742035
SDLK_KP_MEMSUBTRACT 1073742036
SDLK_KP_MEMMULTIPLY 1073742037
SDLK_KP_MEMDIVIDE 1073742038
SDLK_KP_PLUSMINUS 1073742039
SDLK_KP_CLEAR 1073742040
SDLK_KP_CLEARENTRY 1073742041
SDLK_KP_BINARY 1073742042
SDLK_KP_OCTAL 1073742043
SDLK_KP_DECIMAL 1073742044
SDLK_KP_HEXADECIMAL 1073742045
SDLK_LCTRL 1073742048
SDLK_LSHIFT 1073742049
SDLK_LALT 1073742050
SDLK_LGUI 1073742051
SDLK_RCTRL 1073742052
SDLK_RSHIFT 1073742053
SDLK_RALT 1073742054
SDLK_RGUI 1073742055
SDLK_MODE 1073742081
SDLK_AUDIONEXT 1073742082
SDLK_AUDIOPREV 1073742083
SDLK_AUDIOSTOP 1073742084
SDLK_AUDIOPLAY 1073742085
SDLK_AUDIOMUTE 1073742086
SDLK_MEDIASELECT 1073742087
SDLK_WWW 1073742088
SDLK_MAIL 1073742089
SDLK_CALCULATOR 1073742090
SDLK_COMPUTER 1073742091
SDLK_AC_SEARCH 1073742092
SDLK_AC_HOME 1073742093
SDLK_AC_BACK 1073742094
SDLK_AC_FORWARD 1073742095
SDLK_AC_STOP 1073742096
SDLK_AC_REFRESH 1073742097
SDLK_AC_BOOKMARKS 1073742098
SDLK_BRIGHTNESSDOWN 1073742099
SDLK_BRIGHTNESSUP 1073742100
SDLK_DISPLAYSWITCH 1073742101
SDLK_KBDILLUMTOGGLE 1073742102
SDLK_KBDILLUMDOWN 1073742103
SDLK_KBDILLUMUP 1073742104
SDLK_EJECT 1073742105
SDLK_SLEEP 1073742106
SDLK_APP1 1073742107
SDLK_APP2 1073742108
SDLK_AUDIOREWIND 1073742109
SDLK_AUDIOFASTFORWARD 1073742110
SDLK_SOFTLEFT 1073742111
SDLK_SOFTRIGHT 1073742112
SDLK_CALL 1073742113
SDLK_ENDCALL 1073742114
KMOD_NONE 0
KMOD_LSHIFT 1
KMOD_RSHIFT 2
KMOD_LCTRL 64
KMOD_RCTRL 128
KMOD_LALT 256
KMOD_RALT 512
KMOD_LGUI 1024
KMOD_RGUI 2048
KMOD_NUM 4096
KMOD_CAPS 8192
KMOD_MODE 16384
KMOD_SCROLL 32768
KMOD_CTRL 192
KMOD_SHIFT 3
KMOD_ALT 768
KMOD_GUI 3072
KMOD_RESERVED 32768
SDL_SYSTEM_CURSOR_ARROW 0
SDL_SYSTEM_CURSOR_IBEAM 1
SDL_SYSTEM_CURSOR_WAIT 2
SDL_SYSTEM_CURSOR_CROSSHAIR 3
SDL_SYSTEM_CURSOR_WAITARROW 4
SDL_SYSTEM_CURSOR_SIZENWSE 5
SDL_SYSTEM_CURSOR_SIZENESW 6
SDL_SYSTEM_CURSOR_SIZEWE 7
SDL_SYSTEM_CURSOR_SIZENS 8
SDL_SYSTEM_CURSOR_SIZEALL 9
SDL_SYSTEM_CURSOR_NO 10
SDL_SYSTEM_CURSOR_HAND 11
SDL_NUM_SYSTEM_CURSORS 12
SDL_MOUSEWHEEL_NORMAL 0
SDL_MOUSEWHEEL_FLIPPED 1
SDL_JOYSTICK_TYPE_UNKNOWN 0
SDL_JOYSTICK_TYPE_GAMECONTROLLER 1
SDL_JOYSTICK_TYPE_WHEEL 2
SDL_JOYSTICK_TYPE_ARCADE_STICK 3
SDL_JOYSTICK_TYPE_FLIGHT_STICK 4
SDL_JOYSTICK_TYPE_DANCE_PAD 5
SDL_JOYSTICK_TYPE_GUITAR 6
SDL_JOYSTICK_TYPE_DRUM_KIT 7
SDL_JOYSTICK_TYPE_ARCADE_PAD 8
SDL_JOYSTICK_TYPE_THROTTLE 9
SDL_JOYSTICK_POWER_UNKNOWN -1
SDL_JOYSTICK_POWER_EMPTY 0
SDL_JOYSTICK_POWER_LOW 1
SDL_JOYSTICK_POWER_MEDIUM 2
SDL_JOYSTICK_POWER_FULL 3
SDL_JOYSTICK_POWER_WIRED 4
SDL_JOYSTICK_POWER_MAX 5
SDL_SENSOR_INVALID -1
SDL_SENSOR_UNKNOWN 0
SDL_SENSOR_ACCEL 1
SDL_SENSOR_GYRO 2
SDL_SENSOR_ACCEL_L 3
SDL_SENSOR_GYRO_L 4
SDL_SENSOR_ACCEL_R 5
SDL_SENSOR_GYRO_R 6
SDL_CONTROLLER_TYPE_UNKNOWN 0
SDL_CONTROLLER_TYPE_XBOX360 1
SDL_CONTROLLER_TYPE_XBOXONE 2
SDL_CONTROLLER_TYPE_PS3 3
SDL_CONTROLLER_TYPE_PS4 4
SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO 5
SDL_CONTROLLER_TYPE_VIRTUAL 6
SDL_CONTROLLER_TYPE_PS5 7
SDL_CONTROLLER_TYPE_AMAZON_LUNA 8
SDL_CONTROLLER_TYPE_GOOGLE_STADIA 9
SDL_CONTROLLER_TYPE_NVIDIA_SHIELD 10
SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT 11
SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT 12
SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR 13
SDL_CONTROLLER_TYPE_MAX 14
SDL_CONTROLLER_BINDTYPE_NONE 0
SDL_CONTROLLER_BINDTYPE_BUTTON 1
SDL_CONTROLLER_BINDTYPE_AXIS 2
SDL_CONTROLLER_BINDTYPE_HAT 3
SDL_CONTROLLER_AXIS_INVALID -1
SDL_CONTROLLER_AXIS_LEFTX 0
SDL_CONTROLLER_AXIS_LEFTY 1
SDL_CONTROLLER_AXIS_RIGHTX 2
SDL_CONTROLLER_AXIS_RIGHTY 3
SDL_CONTROLLER_AXIS_TRIGGERLEFT 4
SDL_CONTROLLER_AXIS_TRIGGERRIGHT 5
SDL_CONTROLLER_AXIS_MAX 6
SDL_CONTROLLER_BUTTON_INVALID -1
SDL_CONTROLLER_BUTTON_A 0
SDL_CONTROLLER_BUTTON_B 1
SDL_CONTROLLER_BUTTON_X 2
SDL_CONTROLLER_BUTTON_Y 3
SDL_CONTROLLER_BUTTON_BACK 4
SDL_CONTROLLER_BUTTON_GUIDE 5
SDL_CONTROLLER_BUTTON_START 6
SDL_CONTROLLER_BUTTON_LEFTSTICK 7
SDL_CONTROLLER_BUTTON_RIGHTSTICK 8
SDL_CONTROLLER_BUTTON_LEFTSHOULDER 9
SDL_CONTROLLER_BUTTON_RIGHTSHOULDER 10
SDL_CONTROLLER_BUTTON_DPAD_UP 11
SDL_CONTROLLER_BUTTON_DPAD_DOWN 12
SDL_CONTROLLER_BUTTON_DPAD_LEFT 13
SDL_CONTROLLER_BUTTON_DPAD_RIGHT 14
SDL_CONTROLLER_BUTTON_MISC1 15
SDL_CONTROLLER_BUTTON_PADDLE1 16
SDL_CONTROLLER_BUTTON_PADDLE2 17
SDL_CONTROLLER_BUTTON_PADDLE3 18
SDL_CONTROLLER_BUTTON_PADDLE4 19
SDL_CONTROLLER_BUTTON_TOUCHPAD 20
SDL_CONTROLLER_BUTTON_MAX 21
SDL_TOUCH_DEVICE_INVALID -1
SDL_TOUCH_DEVICE_DIRECT 0
SDL_TOUCH_DEVICE_INDIRECT_ABSOLUTE 1
SDL_TOUCH_DEVICE_INDIRECT_RELATIVE 2
SDL_FIRSTEVENT 0
SDL_QUIT 256
SDL_APP_TERMINATING 257
SDL_APP_LOWMEMORY 258
SDL_APP_WILLENTERBACKGROUND 259
SDL_APP_DIDENTERBACKGROUND 260
SDL_APP_WILLENTERFOREGROUND 261
SDL_APP_DIDENTERFOREGROUND 262
SDL_LOCALECHANGED 263
SDL_DISPLAYEVENT 336
SDL_WINDOWEVENT 512
SDL_SYSWMEVENT 513
SDL_KEYDOWN 768
SDL_KEYUP 769
SDL_TEXTEDITING 770
SDL_TEXTINPUT 771
SDL_KEYMAPCHANGED 772
SDL_TEXTEDITING_EXT 773
SDL_MOUSEMOTION 1024
SDL_MOUSEBUTTONDOWN 1025
SDL_MOUSEBUTTONUP 1026
SDL_MOUSEWHEEL 1027
SDL_JOYAXISMOTION 1536
SDL_JOYBALLMOTION 1537
SDL_JOYHATMOTION 1538
SDL_JOYBUTTONDOWN 1539
SDL_JOYBUTTONUP 1540
SDL_JOYDEVICEADDED 1541
SDL_JOYDEVICEREMOVED 1542
SDL_JOYBATTERYUPDATED 1543
SDL_CONTROLLERAXISMOTION 1616
SDL_CONTROLLERBUTTONDOWN 1617
SDL_CONTROLLERBUTTONUP 1618
SDL_CONTROLLERDEVICEADDED 1619
SDL_CONTROLLERDEVICEREMOVED 1620
SDL_CONTROLLERDEVICEREMAPPED 1621
SDL_CONTROLLERTOUCHPADDOWN 1622
SDL_CONTROLLERTOUCHPADMOTION 1623
SDL_CONTROLLERTOUCHPADUP 1624
SDL_CONTROLLERSENSORUPDATE 1625
SDL_CONTROLLERUPDATECOMPLETE_RESERVED_FOR_SDL3 1626
SDL_CONTROLLERSTEAMHANDLEUPDATED 1627
SDL_FINGERDOWN 1792
SDL_FINGERUP 1793
SDL_FINGERMOTION 1794
SDL_DOLLARGESTURE 2048
SDL_DOLLARRECORD 2049
SDL_MULTIGESTURE 2050
SDL_CLIPBOARDUPDATE 2304
SDL_DROPFILE 4096
SDL_DROPTEXT 4097
SDL_DROPBEGIN 4098
SDL_DROPCOMPLETE 4099
SDL_AUDIODEVICEADDED 4352
SDL_AUDIODEVICEREMOVED 4353
SDL_SENSORUPDATE 4608
SDL_RENDER_TARGETS_RESET 8192
SDL_RENDER_DEVICE_RESET 8193
SDL_POLLSENTINEL 32512
SDL_USEREVENT 32768
SDL_LASTEVENT 65535
SDL_ADDEVENT 0
SDL_PEEKEVENT 1
SDL_GETEVENT 2
SDL_HINT_DEFAULT 0
SDL_HINT_NORMAL 1
SDL_HINT_OVERRIDE 2
SDL_LOG_CATEGORY_APPLICATION 0
SDL_LOG_CATEGORY_ERROR 1
SDL_LOG_CATEGORY_ASSERT 2
SDL_LOG_CATEGORY_SYSTEM 3
SDL_LOG_CATEGORY_AUDIO 4
SDL_LOG_CATEGORY_VIDEO 5
SDL_LOG_CATEGORY_RENDER 6
SDL_LOG_CATEGORY_INPUT 7
SDL_LOG_CATEGORY_TEST 8
SDL_LOG_CATEGORY_RESERVED1 9
SDL_LOG_CATEGORY_RESERVED2 10
SDL_LOG_CATEGORY_RESERVED3 11
SDL_LOG_CATEGORY_RESERVED4 12
SDL_LOG_CATEGORY_RESERVED5 13
SDL_LOG_CATEGORY_RESERVED6 14
SDL_LOG_CATEGORY_RESERVED7 15
SDL_LOG_CATEGORY_RESERVED8 16
SDL_LOG_CATEGORY_RESERVED9 17
SDL_LOG_CATEGORY_RESERVED10 18
SDL_LOG_CATEGORY_CUSTOM 19
SDL_LOG_PRIORITY_VERBOSE 1
SDL_LOG_PRIORITY_DEBUG 2
SDL_LOG_PRIORITY_INFO 3
SDL_LOG_PRIORITY_WARN 4
SDL_LOG_PRIORITY_ERROR 5
SDL_LOG_PRIORITY_CRITICAL 6
SDL_NUM_LOG_PRIORITIES 7
SDL_MESSAGEBOX_ERROR 16
SDL_MESSAGEBOX_WARNING 32
SDL_MESSAGEBOX_INFORMATION 64
SDL_MESSAGEBOX_BUTTONS_LEFT_TO_RIGHT 128
SDL_MESSAGEBOX_BUTTONS_RIGHT_TO_LEFT 256
SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT 1
SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT 2
SDL_MESSAGEBOX_COLOR_BACKGROUND 0
SDL_MESSAGEBOX_COLOR_TEXT 1
SDL_MESSAGEBOX_COLOR_BUTTON_BORDER 2
SDL_MESSAGEBOX_COLOR_BUTTON_BACKGROUND 3
SDL_MESSAGEBOX_COLOR_BUTTON_SELECTED 4
SDL_MESSAGEBOX_COLOR_MAX 5
SDL_POWERSTATE_UNKNOWN 0
SDL_POWERSTATE_ON_BATTERY 1
SDL_POWERSTATE_NO_BATTERY 2
SDL_POWERSTATE_CHARGING 3
SDL_POWERSTATE_CHARGED 4
SDL_RENDERER_SOFTWARE 1
SDL_RENDERER_ACCELERATED 2
SDL_RENDERER_PRESENTVSYNC 4
SDL_RENDERER_TARGETTEXTURE 8
SDL_ScaleModeNearest 0
SDL_ScaleModeLinear 1
SDL_ScaleModeBest 2
SDL_TEXTUREACCESS_STATIC 0
SDL_TEXTUREACCESS_STREAMING 1
SDL_TEXTUREACCESS_TARGET 2
SDL_TEXTUREMODULATE_NONE 0
SDL_TEXTUREMODULATE_COLOR 1
SDL_TEXTUREMODULATE_ALPHA 2
SDL_FLIP_NONE 0
SDL_FLIP_HORIZONTAL 1
SDL_FLIP_VERTICAL 2
SDL_SYSWM_UNKNOWN 0
SDL_SYSWM_WINDOWS 1
SDL_SYSWM_X11 2
SDL_SYSWM_DIRECTFB 3
SDL_SYSWM_COCOA 4
SDL_SYSWM_UIKIT 5
SDL_SYSWM_WAYLAND 6
SDL_SYSWM_MIR 7
SDL_SYSWM_WINRT 8
SDL_SYSWM_ANDROID 9
SDL_SYSWM_VIVANTE 10
SDL_SYSWM_OS2 11
SDL_SYSWM_HAIKU 12
SDL_SYSWM_KMSDRM 13
SDL_SYSWM_RISCOS 14
AUDIO_F32 33056
AUDIO_F32LSB 33056
AUDIO_F32MSB 37152
AUDIO_F32SYS 33056
AUDIO_S16 32784
AUDIO_S16LSB 32784
AUDIO_S16MSB 36880
AUDIO_S16SYS 32784
AUDIO_S32 32800
AUDIO_S32LSB 32800
AUDIO_S32MSB 36896
AUDIO_S32SYS 32800
AUDIO_S8 32776
AUDIO_U16 16
AUDIO_U16LSB 16
AUDIO_U16MSB 4112
AUDIO_U16SYS 16
AUDIO_U8 8
SDLK_SCANCODE_MASK 1073741824
SDL_ALPHA_OPAQUE 255
SDL_ALPHA_TRANSPARENT 0
SDL_ASSERT_LEVEL 2
SDL_AUDIOCVT_MAX_FILTERS 9
SDL_AUDIO_ALLOW_ANY_CHANGE 15
SDL_AUDIO_ALLOW_CHANNELS_CHANGE 4
SDL_AUDIO_ALLOW_FORMAT_CHANGE 2
SDL_AUDIO_ALLOW_FREQUENCY_CHANGE 1
SDL_AUDIO_ALLOW_SAMPLES_CHANGE 8
SDL_AUDIO_DRIVER_DUMMY 1
SDL_AUDIO_MASK_BITSIZE 255
SDL_AUDIO_MASK_DATATYPE 256
SDL_AUDIO_MASK_ENDIAN 4096
SDL_AUDIO_MASK_SIGNED 32768
SDL_BIG_ENDIAN 4321
SDL_BUTTON_LEFT 1
SDL_BUTTON_LMASK 1
SDL_BUTTON_MIDDLE 2
SDL_BUTTON_MMASK 2
SDL_BUTTON_RIGHT 3
SDL_BUTTON_RMASK 4
SDL_BUTTON_X1 4
SDL_BUTTON_X1MASK 8
SDL_BUTTON_X2 5
SDL_BUTTON_X2MASK 16
SDL_BYTEORDER 1234
SDL_CACHELINE_SIZE 128
SDL_COMPILEDVERSION 5210
SDL_DISABLE 0
SDL_DONTFREE 4
SDL_ENABLE 1
SDL_FLOATWORDORDER 1234
SDL_FLT_EPSILON 0
SDL_HAPTIC_AUTOCENTER 8192
SDL_HAPTIC_CARTESIAN 1
SDL_HAPTIC_CONSTANT 1
SDL_HAPTIC_CUSTOM 2048
SDL_HAPTIC_DAMPER 256
SDL_HAPTIC_DUMMY 1
SDL_HAPTIC_FRICTION 1024
SDL_HAPTIC_GAIN 4096
SDL_HAPTIC_INERTIA 512
SDL_HAPTIC_INFINITY 4294967295
SDL_HAPTIC_LEFTRIGHT 4
SDL_HAPTIC_PAUSE 32768
SDL_HAPTIC_POLAR 0
SDL_HAPTIC_RAMP 64
SDL_HAPTIC_SAWTOOTHDOWN 32
SDL_HAPTIC_SAWTOOTHUP 16
SDL_HAPTIC_SINE 2
SDL_HAPTIC_SPHERICAL 2
SDL_HAPTIC_SPRING 128
SDL_HAPTIC_STATUS 16384
SDL_HAPTIC_STEERING_AXIS 3
SDL_HAPTIC_TRIANGLE 8
SDL_HAT_CENTERED 0
SDL_HAT_DOWN 4
SDL_HAT_LEFT 8
SDL_HAT_LEFTDOWN 12
SDL_HAT_LEFTUP 9
SDL_HAT_RIGHT 2
SDL_HAT_RIGHTDOWN 6
SDL_HAT_RIGHTUP 3
SDL_HAT_UP 1
SDL_HIDAPI_DISABLED 1
SDL_ICONV_E2BIG 4294967294
SDL_ICONV_EILSEQ 4294967293
SDL_ICONV_EINVAL 4294967292
SDL_ICONV_ERROR 4294967295
SDL_IGNORE 0
SDL_INIT_AUDIO 16
SDL_INIT_EVENTS 16384
SDL_INIT_EVERYTHING 62001
SDL_INIT_GAMECONTROLLER 8192
SDL_INIT_HAPTIC 4096
SDL_INIT_JOYSTICK 512
SDL_INIT_NOPARACHUTE 1048576
SDL_INIT_SENSOR 32768
SDL_INIT_TIMER 1
SDL_INIT_VIDEO 32
SDL_INVALID_SHAPE_ARGUMENT -2
SDL_IPHONE_MAX_GFORCE 5
SDL_JOYSTICK_AXIS_MAX 32767
SDL_JOYSTICK_AXIS_MIN -32768
SDL_JOYSTICK_VIRTUAL 1
SDL_LIL_ENDIAN 1234
SDL_LOADSO_DLOPEN 1
SDL_MAJOR_VERSION 2
SDL_MINOR_VERSION 32
SDL_MIX_MAXVOLUME 128
SDL_MOUSE_TOUCHID -1
SDL_MUTEX_MAXWAIT 4294967295
SDL_MUTEX_TIMEDOUT 1
SDL_NONSHAPEABLE_WINDOW -1
SDL_NULL_WHILE_LOOP_CONDITION 0
SDL_PATCHLEVEL 10
SDL_POWER_HARDWIRED 1
SDL_PREALLOC 1
SDL_PRESSED 1
SDL_QUERY -1
SDL_RELEASED 0
SDL_RLEACCEL 2
SDL_RWOPS_JNIFILE 3
SDL_RWOPS_MEMORY 4
SDL_RWOPS_MEMORY_RO 5
SDL_RWOPS_STDFILE 2
SDL_RWOPS_UNKNOWN 0
SDL_RWOPS_WINFILE 1
SDL_SENSOR_DUMMY 1
SDL_SIMD_ALIGNED 8
SDL_SIZE_MAX 4294967295
SDL_STANDARD_GRAVITY 9
SDL_SWSURFACE 0
SDL_TEXTEDITINGEVENT_TEXT_SIZE 32
SDL_TEXTINPUTEVENT_TEXT_SIZE 32
SDL_THREAD_PTHREAD 1
SDL_TIMER_UNIX 1
SDL_TOUCH_MOUSEID 4294967295
SDL_VIDEO_DRIVER_DUMMY 1
SDL_VIDEO_OPENGL 1
SDL_VIDEO_OPENGL_ES2 1
SDL_VIDEO_RENDER_OGL_ES2 1
SDL_VIRTUAL_JOYSTICK_DESC_VERSION 1
SDL_WINDOWPOS_CENTERED 805240832
SDL_WINDOWPOS_CENTERED_MASK 805240832
SDL_WINDOWPOS_UNDEFINED 536805376
SDL_WINDOWPOS_UNDEFINED_MASK 536805376
SDL_WINDOW_LACKS_SHAPE -3
END
end
