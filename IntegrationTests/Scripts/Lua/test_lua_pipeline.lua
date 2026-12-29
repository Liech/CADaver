cadaver.execute({type = "ClearProject", version = 1})

local asset_guid = "11111111-1111-4111-8111-111111111111"
cadaver.execute({
    type = "GenerateLandscape",
    version = 1,
    assetGuid = asset_guid,
    assetName = "LuaLandscape",
    dimension = 16,
    seed = 1337,
    octaves = 4,
    frequency = 0.05,
    persistence = 0.5,
    lacunarity = 2.0,
    baseHeightRatio = 0.4,
    heightScale = 1.2,
    enableCaves = false,
    caveFrequency = 0.04,
    caveThreshold = 0.12,
    solidThreshold = 0.0
})

assert(cadaver.project.getAssetCount() >= 1, "Expected at least 1 asset in Lua")
assert(cadaver.project.hasAsset({assetGuid = asset_guid}), "Expected generated asset in Lua project")

local asset = cadaver.project.getAsset({assetGuid = asset_guid})
assert(asset.getName() == "LuaLandscape", "Name mismatch in Lua")
