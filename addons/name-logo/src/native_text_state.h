#pragma once
#include <cstdint>
#include <cstring>

// Exact 2.2.01 layout. The caller must enforce the executable hash before use.
namespace name_logo::native_text {
inline constexpr size_t modeOffset=0x1e4,alongPathOffset=0x218;
inline constexpr size_t useBackupOffset=0x220,backupOffset=0x228;
enum class Support {Normal,AlongPath,Variable};
template<class T> inline T read(const void* shape,size_t offset) {
 T value;std::memcpy(&value,static_cast<const unsigned char*>(shape)+offset,sizeof(value));return value;
}
inline Support support(const void* shape) {
 if(read<std::uintptr_t>(shape,alongPathOffset))return Support::AlongPath;
 if(read<int>(shape,modeOffset)!=0)return Support::Variable;
 // An owned backup outline at 0x228 does not make this text-on-a-path.
 return Support::Normal;
}
// Use only on an owned clone. Return its detached backup for native destruction.
inline void* detachBackup(void* clone) {
 auto backup=read<void*>(clone,backupOffset);
 static_cast<unsigned char*>(clone)[useBackupOffset]=0;
 void* empty=nullptr;std::memcpy(static_cast<unsigned char*>(clone)+backupOffset,&empty,sizeof(empty));return backup;
}
}
