#pragma once

#define PLUGIN_NAME "CS2 Force Hammer ID"
#define PLUGIN_FILE_NAME "cs2_force_hammer_id_mm.dll"

#define PLUGIN_AUTHOR "Vitamin"
#define PLUGIN_DESCRIPTION "Alllow copied HammerID to the Schema Properties"
#define PLUGIN_URL "https://gunserver.ru"

#define PLUGIN_VER_MAJOR 1
#define PLUGIN_VER_MINOR 0
#define PLUGIN_VER_BUILD 0
#define PLUGIN_VER_REVISION 0
#define STRINGIFY(x) #x
#define PLUGIN_VERSION_STR_HELER(major, minor, build, rev)  STRINGIFY(major) "." STRINGIFY(minor) "." STRINGIFY(build) "." STRINGIFY(rev)
#define PLUGIN_VERSION_STR PLUGIN_VERSION_STR_HELER(PLUGIN_VER_MAJOR, PLUGIN_VER_MINOR, PLUGIN_VER_BUILD, PLUGIN_VER_REVISION)
#define IDR_VERSIONINFO 1
