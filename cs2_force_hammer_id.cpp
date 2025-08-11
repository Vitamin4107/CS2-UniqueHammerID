#include "cs2_force_hammer_id.hpp"
#include "memory_utils.hpp"
#include "signatures.hpp"

bool CServerPlugin::Load(PluginId id, ISmmAPI* ismm, char* error, size_t maxlen, bool late)
{
    PLUGIN_SAVEVARS();
    GET_V_IFACE_ANY(GetServerFactory, g_pSource2Server, ISource2Server, SOURCE2SERVER_INTERFACE_VERSION);

    MemUtils::SignatureRegistry::Register("ForceGetHammerID", MemData::GetHammerIDSignature);

    if (!MemUtils::SignatureRegistry::Initialize(g_pSource2Server, error, maxlen))
    {
        return false;
    }

    ApplyPatches();
    return true;
}

bool CServerPlugin::Unload(char* error, size_t maxlen)
{
    MemUtils::LibraryManager::Shutdown();
    return true;
}

void CServerPlugin::ApplyPatches()
{
    MemUtils::PatchManager::ApplyPatch("ForceGetHammerID", MemData::GetHammerIDPatch, 0x20);
}