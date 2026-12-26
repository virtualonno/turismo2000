#ifndef TYPE_INFO_H
#define TYPE_INFO_H

/* GNU v2 RTTI lazy initializer used by anonymous-namespace PrintTarget in vsprintf.cpp. */

namespace std { class type_info; }

extern "C" void __rtti_si(void *record, const char *name, const std::type_info *baseRecord);

#endif
