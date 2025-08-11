/*
 * CS2 Force HammerID
 * Copyright (c) 2025 Vitamin
 *
 * This file is part of the CS2 Force HammerID project.
 * Licensed under the BSD-3-Clause License. See LICENSE file in the project root for full license information.
 */

#pragma once

#include "ISmmPlugin.h"
#include "version.h"

class CServerPlugin: public ISmmPlugin
{
public:
	bool Load(PluginId, ISmmAPI*, char*, size_t, bool);
	bool Unload(char*, size_t);
	void AllPluginsLoaded()
	{
	}
	const char* GetAuthor()
	{
		return PLUGIN_AUTHOR;
	}
	const char* GetName()
	{
		return PLUGIN_NAME;
	}
	const char* GetDescription()
	{
		return PLUGIN_DESCRIPTION;
	}
	const char* GetURL()
	{
		return PLUGIN_URL;
	}
	const char* GetLicense()
	{
		return "No License";
	}
	const char* GetDate()
	{
		return __DATE__;
	}
	const char* GetLogTag()
	{
		return "Force_HammerID";
	}
	const char* GetVersion()
	{
		return PLUGIN_VERSION_STR;
	}

private:
	void ApplyPatches();
};

CServerPlugin g_ServerPlugin;
PLUGIN_EXPOSE(CServerPlugin, g_ServerPlugin);