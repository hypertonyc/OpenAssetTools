#include "Loading/Exception/BlockOverflowException.h"
#include "Loading/Exception/InvalidAliasTypeException.h"
#include "Loading/Exception/OutOfFillBoundsException.h"
#include "Loading/ILoadingStream.h"
#include "Utils/MemoryManager.h"
#include "Zone/Stream/ZoneInputStream.h"
#include "Zone/XBlock.h"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <vector>

namespace
{
    class MemoryLoadingStream final : public ILoadingStream
    {
    public:
        explicit MemoryLoadingStream(std::vector<std::uint8_t> data)
            : m_data(std::move(data)),
              m_pos(0u)
        {
        }

        size_t Load(void* buffer, const size_t length) override
        {
            const auto count = std::min(length, m_data.size() - m_pos);
            std::memcpy(buffer, m_data.data() + m_pos, count);
            m_pos += count;

            return count;
        }

        int64_t Pos() override
        {
            return static_cast<int64_t>(m_pos);
        }

    private:
        std::vector<std::uint8_t> m_data;
        size_t m_pos;
    };

    class SingleBlockStream
    {
    public:
        explicit SingleBlockStream(const size_t blockSize)
            : m_block("test", 0, XBlockType::BLOCK_TYPE_NORMAL),
              m_blocks{&m_block},
              m_loading_stream(std::vector<std::uint8_t>(256u, static_cast<std::uint8_t>(0xAB)))
        {
            m_block.Alloc(blockSize);
            m_stream = ZoneInputStream::Create(32u, 4u, m_blocks, 0, m_loading_stream, m_memory, std::nullopt);
            m_stream->PushBlock(0);
        }

        ZoneInputStream& operator*() const
        {
            return *m_stream;
        }

        ZoneInputStream* operator->() const
        {
            return m_stream.get();
        }

    private:
        XBlock m_block;
        std::vector<XBlock*> m_blocks;
        MemoryLoadingStream m_loading_stream;
        MemoryManager m_memory;
        std::unique_ptr<ZoneInputStream> m_stream;
    };

    TEST_CASE("ZoneInputStream: Fill accessors throw when reading past the fill", "[zone-loading][stream]")
    {
        const SingleBlockStream stream(64u);
        const auto fill = stream->LoadWithFill(8u);

        std::uint32_t value;
        REQUIRE_NOTHROW(fill.Fill(value, 4u));
        REQUIRE_THROWS_AS(fill.Fill(value, 6u), OutOfFillBoundsException);
        REQUIRE_THROWS_AS(fill.Fill(value, std::numeric_limits<size_t>::max() - 1u), OutOfFillBoundsException);

        std::uint8_t array[4];
        REQUIRE_NOTHROW(fill.FillArray(array, 4u));
        REQUIRE_THROWS_AS(fill.FillArray(array, 5u), OutOfFillBoundsException);

        void* pointer;
        REQUIRE_NOTHROW(fill.FillPtr(pointer, 4u));
        REQUIRE_THROWS_AS(fill.FillPtr(pointer, 5u), OutOfFillBoundsException);

        REQUIRE_NOTHROW(fill.AtOffset(8u));
        REQUIRE_THROWS_AS(fill.AtOffset(9u), OutOfFillBoundsException);
    }

    TEST_CASE("ZoneInputStream: Throws when a fill does not fit into the block", "[zone-loading][stream]")
    {
        const SingleBlockStream stream(16u);

        REQUIRE_NOTHROW(stream->LoadWithFill(8u));
        REQUIRE_THROWS_AS(stream->AppendToFill(9u), BlockOverflowException);
        REQUIRE_NOTHROW(stream->AppendToFill(8u));
        REQUIRE_THROWS_AS(stream->LoadWithFill(1u), BlockOverflowException);
    }

    TEST_CASE("ZoneInputStream: Throws when filling from an empty block", "[zone-loading][stream]")
    {
        const SingleBlockStream stream(0u);

        auto* dst = stream->Alloc(4u);
        REQUIRE(dst == nullptr);
        REQUIRE_THROWS_AS(stream->LoadDataInBlock(dst, 4u), BlockOverflowException);
        REQUIRE_THROWS_AS(stream->LoadWithFill(4u), BlockOverflowException);
    }

    TEST_CASE("ZoneInputStream: Throws when a load size wraps around the address space", "[zone-loading][stream]")
    {
        const SingleBlockStream stream(16u);
        auto* dst = stream->Alloc(1u);

        REQUIRE_THROWS_AS(stream->LoadDataInBlock(dst, std::numeric_limits<size_t>::max() - 0xFFu), BlockOverflowException);
    }

    TEST_CASE("ZoneInputStream: Throws when an out of block array has more elements than its block has bytes", "[zone-loading][stream]")
    {
        const SingleBlockStream stream(16u);

        REQUIRE(stream->AllocOutOfBlock<std::uint64_t>(4u, 16u) != nullptr);
        REQUIRE_THROWS_AS(stream->AllocOutOfBlock<std::uint64_t>(4u, 17u), BlockOverflowException);
        REQUIRE_THROWS_AS(stream->AllocOutOfBlock<std::uint64_t>(4u, std::numeric_limits<size_t>::max() - 0xFFu), BlockOverflowException);
    }

    TEST_CASE("ZoneInputStream: Throws when an inserted alias is looked up as a different type", "[zone-loading][stream]")
    {
        const SingleBlockStream stream(16u);
        const auto lookupEntry = stream->InsertPointerAliasLookup();

        std::uint32_t inserted = 0u;
        stream->SetInsertedPointerAliasLookup(lookupEntry, &inserted);

        auto* const zonePointer = reinterpret_cast<std::uint32_t*>(lookupEntry + 1u);
        REQUIRE(stream->ConvertOffsetToAliasLookup(zonePointer) == &inserted);
        REQUIRE_THROWS_AS(stream->ConvertOffsetToAliasLookup(reinterpret_cast<float*>(zonePointer)), InvalidAliasTypeException);
    }
} // namespace
