local step_path = "IntegrationTestData/cube.step"
local check_file = io.open(step_path, "rb")
assert(check_file ~= nil, "Could not find test file: " .. step_path)
check_file:close()

local temp_out_path = "temp_lua_step_test.step"

-- 1. Clear project
cadaver.execute({type = "ClearProject", version = 1})

-- 2. Load STEP from binary bytes read locally via cadaver.readFile
local asset_guid = "11111111-1111-4111-8111-111111111115"
cadaver.execute({
    type = "LoadAsset",
    version = 1,
    assetGuid = asset_guid,
    name = "LuaFileStep",
    assetType = "Cad",
    source = cadaver.readFile(step_path)
})
assert(cadaver.project.hasAsset({assetGuid = asset_guid}), "LoadAsset with binary bytes failed in Lua")

-- 3. Save STEP using destination callback
local saved_buf = nil
local function save_dest(buf)
    saved_buf = buf
end

local save_ok = cadaver.project.saveAsset({
    assetGuid = asset_guid,
    regionGuid = "",
    destination = save_dest
})
assert(save_ok, "saveAsset with callback failed in Lua")
assert(saved_buf ~= nil, "Callback did not receive buffer")
assert(#saved_buf > 0, "Received buffer is empty")

-- 4. Clear project
cadaver.execute({type = "ClearProject", version = 1})
assert(cadaver.project.getAssetCount() == 0, "ClearProject failed in Lua")

-- 5. Load STEP using binary buffer
local cb_asset_guid = "11111111-1111-4111-8111-111111111116"
cadaver.execute({
    type = "LoadAsset",
    version = 1,
    assetGuid = cb_asset_guid,
    name = "LuaCallbackStep",
    assetType = "Cad",
    source = saved_buf
})
assert(cadaver.project.hasAsset({assetGuid = cb_asset_guid}), "LoadAsset with binary buffer failed in Lua")

-- 6. Save STEP with filepath in destination
local save_file_ok = cadaver.project.saveAsset({
    assetGuid = cb_asset_guid,
    regionGuid = "",
    destination = temp_out_path
})
assert(save_file_ok, "saveAsset with filepath failed in Lua")

-- 7. Clear project and load STEP from saved file bytes
cadaver.execute({type = "ClearProject", version = 1})
assert(cadaver.project.getAssetCount() == 0)

local file_asset_guid = "11111111-1111-4111-8111-111111111117"
cadaver.execute({
    type = "LoadAsset",
    version = 1,
    assetGuid = file_asset_guid,
    name = "LuaSavedFileStep",
    assetType = "Cad",
    source = cadaver.readFile(temp_out_path)
})
assert(cadaver.project.hasAsset({assetGuid = file_asset_guid}), "LoadAsset with saved file bytes failed in Lua")

-- 8. Clean up
os.remove(temp_out_path)
