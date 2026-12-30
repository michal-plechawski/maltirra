//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2015 Avery Lee
//
//	This program is free software; you can redistribute it and/or modify
//	it under the terms of the GNU General Public License as published by
//	the Free Software Foundation; either version 2 of the License, or
//	(at your option) any later version.
//
//	This program is distributed in the hope that it will be useful,
//	but WITHOUT ANY WARRANTY; without even the implied warranty of
//	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//	GNU General Public License for more details.
//
//	You should have received a copy of the GNU General Public License
//	along with this program; if not, write to the Free Software
//	Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

// Shared profile value encodings, preserving the original Windows contracts.
#ifndef f_AT_SETTINGSVALUEEXCHANGE_H
#define f_AT_SETTINGSVALUEEXCHANGE_H
#include <vd2/system/function.h>
#include <vd2/system/registry.h>
#include <vd2/system/bitmath.h>
#include <vd2/system/VDString.h>
#include <at/atcore/enumparse.h>
#include <cmath>
namespace ATSettingsValueExchange {
inline void Bool(bool write,VDRegistryKey& key,const char *name,const vdfunction<bool()>& getter,const vdfunction<void(bool)>& setter) {
	if(write) key.setBool(name,getter()); else setter(key.getBool(name,getter()));
}
inline void Int32(bool write,VDRegistryKey& key,const char *name,const vdfunction<sint32()>& getter,const vdfunction<void(sint32)>& setter) {
	if(write) key.setInt(name,getter()); else setter(key.getInt(name,getter()));
}
template<class T>
void Enum(bool write,VDRegistryKey& key,const char *name,T count,const vdfunction<T()>& getter,const vdfunction<void(T)>& setter) {
	if(write) key.setInt(name,(int)getter()); else setter((T)key.getEnumInt(name,(int)count,(int)getter()));
}
template<class T>
void Enum(bool write,VDRegistryKey& key,const char *name,const vdfunction<T()>& getter,const vdfunction<void(T)>& setter) {
	if(write) key.setString(name,ATEnumToString<T>(getter()));
	else { VDStringW value; key.getString(name,value); setter(ATParseEnum<T>(value).mValue); }
}
inline float GetFloat(VDRegistryKey& key,const char *name,float defaultValue) {
	const float value=VDGetIntAsFloat(key.getInt(name,VDGetFloatAsInt(defaultValue)));
	return std::isfinite(value) ? value : defaultValue;
}
inline void Float(bool write,VDRegistryKey& key,const char *name,const vdfunction<float()>& getter,const vdfunction<void(float)>& setter) {
	if(write) key.setInt(name,VDGetFloatAsInt(getter())); else setter(GetFloat(key,name,getter()));
}
}
#endif
