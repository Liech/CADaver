import os
import uuid

def find_voxel_guid():
    for a in cadaver["project"]["getAssets"]():
        if a["getType"]() == "Voxel1Bit":
            return a["getId"]()
    return None

temp_out_path = os.path.abspath("temp_python_svo_test.svo")

# 1. Clear project
cadaver["execute"]({"type": "ClearProject", "version": 1})

# 2. Generate a small landscape to produce an SVO voxel asset
asset_guid = str(uuid.uuid4())
cadaver["execute"]({
    "type": "GenerateLandscape",
    "version": 1,
    "assetGuid": asset_guid,
    "assetName": "SourceLandscape",
    "dimension": 8,
    "seed": 1337,
    "octaves": 4,
    "frequency": 0.05,
    "persistence": 0.5,
    "lacunarity": 2.0,
    "baseHeightRatio": 0.4,
    "heightScale": 1.2,
    "enableCaves": False,
    "caveFrequency": 0.04,
    "caveThreshold": 0.12,
    "solidThreshold": 0.0
})
assert cadaver["project"]["hasAsset"]({"assetGuid": asset_guid}), "GenerateLandscape failed"
voxel_guid = find_voxel_guid()
assert voxel_guid is not None, "Voxel1Bit missing after GenerateLandscape"

# 3. Save Voxel asset using destination callback
saved_data = None
def save_dest(data):
    global saved_data
    saved_data = data

save_ok = cadaver["project"]["saveAsset"]({
    "assetGuid": voxel_guid,
    "regionGuid": "",
    "destination": save_dest
})
assert save_ok, "saveAsset with callback failed"
assert saved_data is not None and len(saved_data) > 0, "Callback did not receive binary data"

# 4. Clear project
cadaver["execute"]({"type": "ClearProject", "version": 1})
assert cadaver["project"]["getAssetCount"]() == 0

# 5. Load SVO using binary data directly
cb_asset_guid = str(uuid.uuid4())
cadaver["execute"]({
    "type": "LoadAsset",
    "version": 1,
    "assetGuid": cb_asset_guid,
    "name": "CallbackSvo",
    "assetType": "Voxel1Bit",
    "source": saved_data
})
assert cadaver["project"]["hasAsset"]({"assetGuid": cb_asset_guid}), "LoadAsset with binary data failed"
cb_voxel_guid = find_voxel_guid()
assert cb_voxel_guid is not None, "Voxel1Bit missing after LoadAsset (binary)"

# 6. Save SVO with filepath in destination
save_file_ok = cadaver["project"]["saveAsset"]({
    "assetGuid": cb_voxel_guid,
    "regionGuid": "",
    "destination": temp_out_path
})
assert save_file_ok, "saveAsset with filepath failed"
assert os.path.exists(temp_out_path), "Destination file was not created"
assert os.path.getsize(temp_out_path) > 0, "Destination file is empty"

# 7. Clear project and load SVO from saved file bytes
cadaver["execute"]({"type": "ClearProject", "version": 1})
assert cadaver["project"]["getAssetCount"]() == 0

with open(temp_out_path, "rb") as f:
    svo_bytes = f.read()

file_asset_guid = str(uuid.uuid4())
cadaver["execute"]({
    "type": "LoadAsset",
    "version": 1,
    "assetGuid": file_asset_guid,
    "name": "FileSvo",
    "assetType": "Voxel1Bit",
    "source": svo_bytes
})
assert cadaver["project"]["hasAsset"]({"assetGuid": file_asset_guid}), "LoadAsset with file bytes failed"
assert find_voxel_guid() is not None, "Voxel1Bit missing after LoadAsset (file)"

# 8. Clean up
if os.path.exists(temp_out_path):
    os.remove(temp_out_path)
