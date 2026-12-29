import os
import sys
import uuid

step_path = os.path.abspath(os.path.join("IntegrationTestData", "cube.step"))
if not os.path.exists(step_path):
    raise FileNotFoundError(f"Could not find test file: {step_path}")
temp_out_path = os.path.abspath("temp_python_step_test.step")

# 1. Clear project
res = cadaver({"type": "ClearProject", "version": 1})
assert res.get("type") == "ClearProject", f"ClearProject failed: {res}"

# 2. Load STEP from binary bytes read locally
with open(step_path, "rb") as f:
    step_bytes = f.read()

load_res = cadaver({
    "type": "LoadAsset",
    "version": 1,
    "assetGuid": str(uuid.uuid4()),
    "name": "FileStep",
    "assetType": "Cad",
    "source": step_bytes
})
assert load_res.get("type") == "LoadAsset", f"LoadAsset with binary bytes failed: {load_res}"
asset_guid = load_res.get("assetGuid")
assert asset_guid, "Missing assetGuid"

# 3. Save STEP using destination callback
saved_data = None
def save_dest(data):
    global saved_data
    saved_data = data

save_res = cadaver({
    "type": "SaveAsset",
    "version": 1,
    "assetGuid": asset_guid,
    "destination": save_dest
})
assert save_res.get("type") == "SaveAsset", f"SaveAsset with callback failed: {save_res}"
assert saved_data is not None and len(saved_data) > 0, "Callback did not receive binary data"

# 4. Clear project
res = cadaver({"type": "ClearProject", "version": 1})
assert res.get("type") == "ClearProject"

# 5. Load STEP using binary data directly
cb_load_res = cadaver({
    "type": "LoadAsset",
    "version": 1,
    "assetGuid": str(uuid.uuid4()),
    "name": "CallbackStep",
    "assetType": "Cad",
    "source": saved_data
})
assert cb_load_res.get("type") == "LoadAsset", f"LoadAsset with binary data failed: {cb_load_res}"
cb_asset_guid = cb_load_res.get("assetGuid")
assert cb_asset_guid, "Missing assetGuid from callback load"

# 6. Save STEP with filepath fallback in destination
save_file_res = cadaver({
    "type": "SaveAsset",
    "version": 1,
    "assetGuid": cb_asset_guid,
    "destination": temp_out_path
})
assert save_file_res.get("type") == "SaveAsset", f"SaveAsset with filepath failed: {save_file_res}"
assert os.path.exists(temp_out_path), "Destination file was not created"
assert os.path.getsize(temp_out_path) > 0, "Destination file is empty"

# 7. Clear project and load STEP with filepath fallback from saved file
res = cadaver({"type": "ClearProject", "version": 1})
assert res.get("type") == "ClearProject"

with open(temp_out_path, "rb") as f:
    saved_file_bytes = f.read()

file_load_res = cadaver({
    "type": "LoadAsset",
    "version": 1,
    "assetGuid": str(uuid.uuid4()),
    "name": "SavedFileStep",
    "assetType": "Cad",
    "source": saved_file_bytes
})
assert file_load_res.get("type") == "LoadAsset", f"LoadAsset with saved file bytes failed: {file_load_res}"

# 8. Clean up
if os.path.exists(temp_out_path):
    os.remove(temp_out_path)
