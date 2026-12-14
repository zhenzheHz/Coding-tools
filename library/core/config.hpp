#ifndef ZZ_LIBRARY_CORE_CONFIG_HPP
#define ZZ_LIBRARY_CORE_CONFIG_HPP

// One switch for every runtime check in zzlib: argument validation, index checks and the like.
// rr compiles with -DLOCAL, which turns it on; ccb and judges build without it, so checks cost nothing.
// Define ZZ_LIBRARY_DEBUG yourself to keep the checks without LOCAL.
#if defined(LOCAL) && !defined(ZZ_LIBRARY_DEBUG)
#define ZZ_LIBRARY_DEBUG
#endif

#endif // ZZ_LIBRARY_CORE_CONFIG_HPP
