local function find_voxel_guid()
    local assets = cadaver.project.getAssets()
    for _, a in ipairs(assets) do
        if a.getType() == "Voxel1Bit" then
            return a.getId()
        end
    end
    return nil
end

local temp_out_path = "temp_lua_svo_test.svo"

-- 1. Clear project
cadaver.execute({type = "ClearProject", version = 1})

-- 2. Generate Landscape
local asset_guid = "11111111-1111-4111-8111-111111111112"
cadaver.execute({
    type = "GenerateLandscape",
    version = 1,
    assetGuid = asset_guid,
    assetName = "LuaLandscape",
    dimension = 8,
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
assert(cadaver.project.hasAsset({assetGuid = asset_guid}), "GenerateLandscape failed in Lua")
local voxel_guid = find_voxel_guid()
assert(voxel_guid ~= nil, "Voxel1Bit missing after GenerateLandscape in Lua")

-- 3. Save Voxel asset using destination callback
local saved_buf = nil
local function save_dest(buf)
    saved_buf = buf
end

local save_ok = cadaver.project.saveAsset({
    assetGuid = voxel_guid,
    regionGuid = "",
    destination = save_dest
})
assert(save_ok, "saveAsset with callback failed in Lua")
assert(saved_buf ~= nil, "Callback did not receive buffer")
assert(#saved_buf > 0, "Received buffer is empty")

-- 4. Clear project
cadaver.execute({type = "ClearProject", version = 1})
assert(cadaver.project.getAssetCount() == 0)

-- 5. Load SVO using binary buffer
local cb_asset_guid = "11111111-1111-4111-8111-111111111113"
cadaver.execute({
    type = "LoadAsset",
    version = 1,
    assetGuid = cb_asset_guid,
    name = "LuaCallbackSvo",
    assetType = "Voxel1Bit",
    source = saved_buf
})
assert(cadaver.project.hasAsset({assetGuid = cb_asset_guid}), "LoadAsset with binary buffer failed in Lua")
local cb_voxel_guid = find_voxel_guid()
assert(cb_voxel_guid ~= nil, "Voxel1Bit missing after LoadAsset (buffer) in Lua")

-- 6. Save SVO with filepath in destination
local save_file_ok = cadaver.project.saveAsset({
    assetGuid = cb_voxel_guid,
    regionGuid = "",
    destination = temp_out_path
})
assert(save_file_ok, "saveAsset with filepath failed in Lua")

-- 7. Clear project and load SVO from saved file bytes
cadaver.execute({type = "ClearProject", version = 1})
assert(cadaver.project.getAssetCount() == 0)

local file_asset_guid = "11111111-1111-4111-8111-111111111114"
cadaver.execute({
    type = "LoadAsset",
    version = 1,
    assetGuid = file_asset_guid,
    name = "LuaFileSvo",
    assetType = "Voxel1Bit",
    source = cadaver.readFile(temp_out_path)
})
assert(cadaver.project.hasAsset({assetGuid = file_asset_guid}), "LoadAsset with file bytes failed in Lua")
assert(find_voxel_guid() ~= nil, "Voxel1Bit missing after LoadAsset (file) in Lua")

-- 8. Clean up
os.remove(temp_out_path)
