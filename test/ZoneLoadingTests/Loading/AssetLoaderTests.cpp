#include "Loading/AssetLoader.h"
#include "Loading/Exception/MissingAssetNameException.h"
#include "Loading/ILoadingStream.h"
#include "Utils/MemoryManager.h"
#include "Zone/Stream/ZoneInputStream.h"
#include "Zone/XBlock.h"
#include "Zone/Zone.h"

#include <catch2/catch_test_macros.hpp>
#include <memory>
#include <vector>

namespace
{
    class EmptyLoadingStream final : public ILoadingStream
    {
    public:
        size_t Load(void*, size_t) override
        {
            return 0u;
        }

        int64_t Pos() override
        {
            return 0;
        }
    };

    class TestAssetLoader final : public AssetLoader
    {
    public:
        TestAssetLoader(Zone& zone, ZoneInputStream& stream)
            : AssetLoader(0, zone, stream)
        {
        }

        void LinkUnnamedAsset() const
        {
            const char* name = nullptr;
            LinkAsset(name, nullptr, {}, {}, {});
        }

        void GetUnnamedAssetInfo() const
        {
            const char* name = nullptr;
            (void)GetAssetInfo(name);
        }
    };

    TEST_CASE("AssetLoader: Throws for assets without a name", "[zone-loading]")
    {
        Zone zone("test", 0, GameId::IW3, GamePlatform::PC);
        XBlock block("test", 0, XBlockType::BLOCK_TYPE_NORMAL);
        std::vector<XBlock*> blocks{&block};
        EmptyLoadingStream loadingStream;
        MemoryManager memory;
        const auto stream = ZoneInputStream::Create(32u, 4u, blocks, 0, loadingStream, memory, std::nullopt);

        const TestAssetLoader loader(zone, *stream);

        REQUIRE_THROWS_AS(loader.LinkUnnamedAsset(), MissingAssetNameException);
        REQUIRE_THROWS_AS(loader.GetUnnamedAssetInfo(), MissingAssetNameException);
    }
} // namespace
