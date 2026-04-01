/*
 * td_templates.cpp — Explicit template instantiations.
 * Include vector.cpp to get template definitions, then force instantiation.
 */
#include "function.h"
#include "vector.cpp"

/* Explicit instantiations for all DynamicVectorClass types used */
template class VectorClass<ObjectClass*>;
template class VectorClass<int>;
template class VectorClass<char*>;
template class VectorClass<char const*>;
template class VectorClass<BaseNodeClass>;
template class VectorClass<FileEntryClass*>;
template class VectorClass<TriggerClass*>;

template class DynamicVectorClass<ObjectClass*>;
/* DynamicVectorClass<int> — manual instantiation to avoid Delete ambiguity */
template DynamicVectorClass<int>::DynamicVectorClass(unsigned int, int const*);
template int DynamicVectorClass<int>::Resize(unsigned int, int const*);
template int DynamicVectorClass<int>::ID(int const&);
template class DynamicVectorClass<char*>;
template class DynamicVectorClass<char const*>;
template class DynamicVectorClass<BaseNodeClass>;
template class DynamicVectorClass<FileEntryClass*>;
template class DynamicVectorClass<TriggerClass*>;

/* Additional VectorClass instantiations needed by linker */
template class VectorClass<CellClass>;
template class VectorClass<char>;
template class VectorClass<unsigned char>;
template class VectorClass<void*>;
template class VectorClass<PhoneEntryClass*>;
template class VectorClass<NodeNameTag*>;

template class DynamicVectorClass<char>;
template class DynamicVectorClass<void*>;
template class DynamicVectorClass<PhoneEntryClass*>;
template class DynamicVectorClass<NodeNameTag*>;

/* CCPtr<T> instantiations are in ccptr.cpp (definitions moved before instantiation
** list to satisfy Clang's stricter template rules vs. GCC).
** MixFileClass<CCFileClass> is instantiated in mixfile.cpp itself. */
