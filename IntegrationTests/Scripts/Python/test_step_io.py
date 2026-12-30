import os
import uuid

step_path = os.path.abspath(os.path.join("IntegrationTestData", "cube.step"))
if not os.path.exists(step_path):
    raise FileNotFoundError(f"Could not find test file: {step_path}")
temp_out_path = os.path.abspath("temp_python_step_test.step")

# 1. Clear project
cadaver["execute"]({"type": "ClearProject", "version": 1})

# 2. Load STEP from binary bytes read locally
with open(step_path, "rb") as f:
    step_bytes = f.read()

asset_guid = str(uuid.uuid4())
cadaver["execute"]({
    "type": "LoadAsset",
    "version": 1,
    "assetGuid": asset_guid,
    "name": "FileStep",
    "assetType": "Cad",
    "source": step_bytes
})
assert cadaver["project"]["hasAsset"]({"assetGuid": asset_guid}), "LoadAsset with binary bytes failed"

# 3. Save STEP using destination callback
saved_data = None
def save_dest(data):
    global saved_data
    saved_data = data

save_ok = cadaver["project"]["saveAsset"]({
    "assetGuid": asset_guid,
    "regionGuid": "",
    "destination": save_dest
})
assert save_ok, "saveAsset with callback failed"
assert saved_data is not None and len(saved_data) > 0, "Callback did not receive binary data"

# 4. Clear project
cadaver["execute"]({"type": "ClearProject", "version": 1})
assert cadaver["project"]["getAssetCount"]() == 0

# 5. Load STEP using binary data directly
cb_asset_guid = str(uuid.uuid4())
cadaver["execute"]({
    "type": "LoadAsset",
    "version": 1,
    "assetGuid": cb_asset_guid,
    "name": "CallbackStep",
    "assetType": "Cad",
    "source": saved_data
})
assert cadaver["project"]["hasAsset"]({"assetGuid": cb_asset_guid}), "LoadAsset with binary data failed"

# 6. Save STEP with filepath in destination
save_file_ok = cadaver["project"]["saveAsset"]({
    "assetGuid": cb_asset_guid,
    "regionGuid": "",
    "destination": temp_out_path
})
assert save_file_ok, "saveAsset with filepath failed"
assert os.path.exists(temp_out_path), "Destination file was not created"
assert os.path.getsize(temp_out_path) > 0, "Destination file is empty"

# 7. Clear project and load STEP from saved file bytes
cadaver["execute"]({"type": "ClearProject", "version": 1})
assert cadaver["project"]["getAssetCount"]() == 0

with open(temp_out_path, "rb") as f:
    saved_file_bytes = f.read()

file_asset_guid = str(uuid.uuid4())
cadaver["execute"]({
    "type": "LoadAsset",
    "version": 1,
    "assetGuid": file_asset_guid,
    "name": "SavedFileStep",
    "assetType": "Cad",
    "source": saved_file_bytes
})
assert cadaver["project"]["hasAsset"]({"assetGuid": file_asset_guid}), "LoadAsset with saved file bytes failed"

# 8. Clean up
if os.path.exists(temp_out_path):
    os.remove(temp_out_path)
