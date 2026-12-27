// Inline copy constructors for libgcc exception classes.
//
// exception.cc compiles with -fkeep-inline-functions so the out-of-line
// std::exception and std::bad_exception constructors and destructors emit
// in their retail link order. Keeping these four copy constructors under an
// unimplemented #pragma interface lets ee-gcc inline them at throw sites
// without emitting out-of-line copy-constructor bodies.

#ifndef __EXCEPTION_COPY_H__
#define __EXCEPTION_COPY_H__

#pragma interface "exception_copy.h"

inline std::exception::exception (const std::exception &) { }
inline std::bad_exception::bad_exception (const std::bad_exception &other) : exception (other) { }
inline std::bad_cast::bad_cast (const std::bad_cast &other) : exception (other) { }
inline std::bad_typeid::bad_typeid (const std::bad_typeid &other) : exception (other) { }

#endif
