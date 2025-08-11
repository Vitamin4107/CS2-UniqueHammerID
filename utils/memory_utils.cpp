#include "memory_utils.hpp"
#include "version.h"
#include <ISmmPlugin.h>

extern SourceMM::ISmmAPI* g_SMAPI;

using namespace MemUtils;

// ===================================================================
// LibraryManager Implementation
// ===================================================================

void* LibraryManager::GetSignature(const void* pModule, const std::string& pattern)
{
    ModuleScanner scanner;
    if (!scanner.SetupLibrary(pModule))
    {
        return nullptr; 
    }

    auto newStart = reinterpret_cast<std::uintptr_t>(scanner.GetBase());
    auto newEnd   = reinterpret_cast<std::uintptr_t>(scanner.GetEnd());

    size_t idx = 0;
    for (; idx < m_vecModules.size(); ++idx)
    {
        const auto& m = m_vecModules[idx];
        auto existStart = reinterpret_cast<std::uintptr_t>(m.GetBase());
        auto existEnd   = reinterpret_cast<std::uintptr_t>(m.GetEnd());

        if (newStart < existEnd && existStart < newEnd)
        {
            break;
        }
    }

    if (idx == m_vecModules.size())
        m_vecModules.push_back(std::move(scanner));

    Signature sig(pattern);
    return m_vecModules[idx].FindSignature(sig);
}

void LibraryManager::Shutdown() noexcept
{
    Clear();
    PatchManager::RestoreAllPatches();
    SignatureRegistry::Clear();
}

// ===================================================================
// MemoryPatch Implementation
// ===================================================================

void MemoryPatch::Restore()
{
    if (!m_address || m_originalBytes.empty())
    {
        return;
    }

    // Restore original bytes
    std::memcpy(m_address, m_originalBytes.data(), m_originalBytes.size());

    // Restore original memory access if it was changed
    // Note: This assumes that the original access bits were valid
    if (m_originalAccess != -1)
    {
        SourceHook::SetMemAccess(m_address, m_originalBytes.size(), m_originalAccess);
    }
}

// ===================================================================
// ModuleScanner Implementation
// ===================================================================

bool ModuleScanner::SetupLibrary(const void* pLibrary)
{
    if (!pLibrary)
    {
        return false;
    }

    MEMORY_BASIC_INFORMATION memInfo{};
    if (!VirtualQuery(pLibrary, &memInfo, sizeof(memInfo)))
    {
        return false;
    }

    auto* pBaseAddr = static_cast<uint8_t*>(memInfo.AllocationBase);
    if (!pBaseAddr)
    {
        return false;
    }

    auto it = s_moduleCache.find(pBaseAddr);
    if (it != s_moduleCache.end())
    {
        m_pBase = it->first;
        m_uSize = it->second;
        return true;
    }

    auto pDOS = reinterpret_cast<IMAGE_DOS_HEADER*>(pBaseAddr);

    if (pDOS->e_magic != IMAGE_DOS_SIGNATURE)
    {
        return false;
    }

    auto pNT = reinterpret_cast<IMAGE_NT_HEADERS*>(pBaseAddr + pDOS->e_lfanew);
    if (pNT->Signature != IMAGE_NT_SIGNATURE)
    {
        return false;
    }

    IMAGE_FILE_HEADER& pFile = pNT->FileHeader;
    IMAGE_OPTIONAL_HEADER& pOptional = pNT->OptionalHeader;

    if (pOptional.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC ||
        !(pFile.Characteristics & IMAGE_FILE_DLL))
    {
        return false;
    }

    m_pBase = static_cast<void*>(pBaseAddr);
    m_uSize = pOptional.SizeOfImage;

    return true;
}

void* ModuleScanner::FindSignature(const Signature& sig) const
{
    if (!m_pBase)
    {
        return nullptr;
    }

    const auto& pattern = sig.Bytes();
    const size_t patternSize = pattern.size();

    if (pattern.empty() || m_uSize < patternSize)
    {
        return nullptr;
    }

    auto* haystack = reinterpret_cast<std::byte*>(m_pBase);

    for (size_t i = 0; i <= m_uSize - patternSize; i++)
    {
        bool match = true;
        for (size_t j = 0; j < patternSize; j++)
        {
            if (pattern[j] == WILDCARD_MARKER)
            {
                continue;
            }

            if (haystack[i + j] != pattern[j])
            {
                match = false;
                break;
            }
        }

        if (!match)
        {
            continue;
        }

        return haystack + i;
    }

    return nullptr;
}

// ===================================================================
// PatchManager Implementation
// ===================================================================

void PatchManager::ApplyPatch(std::string_view signature, std::string_view patch_data, uintptr_t offset)
{
    auto patchBytes = MemUtils::ParseHexPattern(patch_data);
    if (patchBytes.empty())
    {
        return;
    }

    void* address = MemUtils::SignatureRegistry::Get<void*>(signature);
    if (!address)
    {
        return;
    }

    auto* patchAddress = reinterpret_cast<uint8_t*>(address);
    patchAddress += offset;

    auto patch = std::make_unique<MemoryPatch>(patchAddress, patchBytes.size());
    patch->Apply(patchBytes);

    m_patches.push_back(std::move(patch));
}

void PatchManager::ApplyPatch(std::string_view signature, std::string_view patch_data)
{
    ApplyPatch(signature, patch_data, 0);
}

void PatchManager::RestoreAllPatches() noexcept
{
    for (auto& patch : m_patches)
    {
        if (patch)
        {
            patch->Restore();
        }
    }

    m_patches.clear();
}

// =====================================================================
// Signature Implementation
// =====================================================================

void Signature::Parse(const std::string_view pattern)
{
    vecBytes.clear();
    std::istringstream iss{std::string(pattern)};
    std::string token;

    while (iss >> token)
    {
        if (token == "?" || token == "??")
        {
            vecBytes.push_back(WILDCARD_MARKER);
            continue;
        }

        unsigned int val;
        std::istringstream tokenStream(token);
        tokenStream >> std::hex >> val;

        if (tokenStream.fail() || val > 0xFF)
        {
            META_CONPRINTF( "Bad token in signature pattern: '%s' - skipping (pattern: '%.*s')\n",
                            token.c_str(),
                            static_cast<int>(pattern.size()), pattern.data());
            continue;
        }

        vecBytes.push_back(static_cast<std::byte>(val));
    }
}

// =====================================================================
// SignatureRegistry Implementation
// =====================================================================

bool SignatureRegistry::Initialize(const void* pModule, char* error, size_t maxlen)
{
    auto& patterns = GetPatterns();
    auto& map = GetMap();
    map.clear();

    std::vector<std::string> missing;
    for (const auto& [key, pattern]: patterns)
    {
        void* pAddr = LibraryManager::GetSignature(pModule, pattern);
        if (!pAddr)
        {
            missing.push_back(key);
        }
        else
        {
            map[key] = pAddr;
        }
    }

    if (missing.empty())
    {
        return true;
    }

    std::string msg = "Missing signatures: ";
    for (size_t i = 0; i < missing.size(); ++i)
    {
        if (i)
        {
            msg += ", ";
        }
        msg += missing[i];
    }
    msg += ". Please contact " PLUGIN_AUTHOR ".";

    strncpy_s(error, maxlen, msg.c_str(), _TRUNCATE);
    return false;
}