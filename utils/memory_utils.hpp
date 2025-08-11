#pragma once

#include <array>
#include <sstream>
#include <unordered_map>
#include "sh_memory.h"

namespace MemUtils
{
	static constexpr std::byte WILDCARD_MARKER{0x2A};

	// =====================================================================
	template<typename T>
	inline T* GetRipRelative(void* pBase, size_t offsetPos = 0x03, size_t instrLen = 0x07)
	{
		auto base = reinterpret_cast<uint8_t*>(pBase);
		int32_t rel = *reinterpret_cast<int32_t*>(base + offsetPos);
		uintptr_t rip = reinterpret_cast<uintptr_t>(pBase) + instrLen;

		return reinterpret_cast<T*>(rip + rel);
	}
	// =====================================================================
	inline bool IsHexDigit(const char c)
	{
		return std::isxdigit(static_cast<unsigned char>(c)) != 0;
	}
	inline std::vector<std::byte> ParseHexPattern(const std::string_view pattern)
	{
		std::vector<std::byte> bytes;
		for (size_t i = 0; i < pattern.size();)
		{
			// Skip spaces and other separators
			while (i < pattern.size() && std::isspace(static_cast<unsigned char>(pattern[i])))
			{
				++i;
			}
			if (i >= pattern.size())
			{
				break;
			}

			if (i + 1 >= pattern.size() || !IsHexDigit(pattern[i]) || !IsHexDigit(pattern[i + 1]))
			{
				return {};
			}

			std::string byteStr{pattern.substr(i, 2)};
			i += 2;

			uint8_t byteValue = static_cast<uint8_t>(std::stoi(byteStr, nullptr, 16));
			bytes.push_back(static_cast<std::byte>(byteValue));
		}

		return bytes;
	}
	// =====================================================================
	class MemoryPatch
	{
	private:
		void* m_address;
		std::vector<std::byte> m_originalBytes;
		int m_originalAccess;

	public:
		MemoryPatch(void* address, size_t size): m_address(address), m_originalAccess(-1)
		{
			if (address && size > 0)
			{
				m_originalBytes.resize(size);
				std::memcpy(m_originalBytes.data(), address, size);

				if (!SourceHook::GetPageBits(address, &m_originalAccess))
				{
					m_originalAccess = -1; // Failed to get original access bits
				}
			}
		}
		template<typename T>
		void Apply(const T& patch_data)
		{
			if (m_address &&
				!m_originalBytes.empty() &&
				patch_data.size() == m_originalBytes.size())
			{
				SourceHook::MakePageWritable(m_address);
				std::memcpy(m_address, patch_data.data(), patch_data.size());
			}
		}
		void Restore();

		MemoryPatch(const MemoryPatch&) = delete;
		MemoryPatch& operator=(const MemoryPatch&) = delete;
		MemoryPatch(MemoryPatch&&) = default;
		MemoryPatch& operator=(MemoryPatch&&) = default;
	};

	// Signature class to represent a byte pattern
    class Signature
    {
    public:
		Signature() = default;

		explicit Signature(const std::string& pattern)
		{
			Parse(pattern);
		}

		void Parse(const std::string_view pattern);
		const std::vector<std::byte>& Bytes() const noexcept
		{
			return vecBytes;
		}

    private:
        std::vector<std::byte> vecBytes;
    };

	class ModuleScanner
	{
	public:
		ModuleScanner() : m_pBase(nullptr), m_uSize(0)
		{
		}
		bool SetupLibrary(const void*);
		void* FindSignature(const Signature&) const;
		const void* GetBase() const noexcept
		{
			return m_pBase;
		}
		const void* GetEnd() const noexcept
		{
			return static_cast<const std::byte*>(m_pBase) + m_uSize;
		}

	private:
		void*	m_pBase;
		size_t	m_uSize;

		static inline std::unordered_map<void*, size_t> s_moduleCache;
 	};

	class LibraryManager
	{
	public:
       	static void* GetSignature(const void*, const std::string&);

        static void Clear() noexcept
        {
            m_vecModules.clear();
        }

        static size_t Count() noexcept
        {
            return m_vecModules.size();
        }

		static void Shutdown() noexcept;

    private:
        static inline std::vector<ModuleScanner> m_vecModules;
    };

	class PatchManager
	{
	public:
		static void ApplyPatch(std::string_view, std::string_view, uintptr_t);
		static void ApplyPatch(std::string_view, std::string_view);
		static void RestoreAllPatches() noexcept;

	private:
		static inline std::vector<std::unique_ptr<MemoryPatch>> m_patches;
	};

	class SignatureRegistry
	{
	public:
		static inline void Register(std::string_view key, const std::string& pattern)
		{
			GetPatterns().emplace_back(std::string(key), pattern);
		}

		static bool Initialize(const void*, char*, size_t);

		// Get a signature by key
		template<typename T>
		static T Get(std::string_view key)
		{
			return reinterpret_cast<T>(GetMap().at(std::string(key)));
		}
		static void Clear() noexcept
		{
			GetPatterns().clear();
			GetMap().clear();
		}
	private:
		static std::vector<std::pair<std::string, std::string>>& GetPatterns()
		{
			static std::vector<std::pair<std::string, std::string>> patterns;
			return patterns;
		}
		static std::unordered_map<std::string, void*>& GetMap()
		{
			static std::unordered_map<std::string, void*> map;
			return map;
		}
	};
}