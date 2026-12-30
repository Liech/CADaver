import uuid

cadaver["execute"]({"type": "ClearProject", "version": 1})

guid = str(uuid.uuid4())
cadaver["execute"]({
    "type": "GenerateLandscape",
    "version": 1,
    "assetGuid": guid,
    "assetName": "IntegrationLandscape",
    "dimension": 16,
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

assert cadaver["project"]["getAssetCount"]() >= 2, f"Expected at least 2 assets, got: {cadaver['project']['getAssetCount']()}"
assert any(a["getName"]() == "IntegrationLandscape" for a in cadaver["project"]["getAssets"]()), "Expected IntegrationLandscape in assets"

asset = cadaver["project"]["getAsset"]({"assetGuid": guid})
assert asset["getType"]() == "BoxRegion", f"Expected BoxRegion, got: {asset['getType']()}"
assert asset["getName"]() == "IntegrationLandscape", f"Name mismatch: {asset['getName']()}"
assert len(asset["getBounds"]()["min"]) == 3, f"Expected 3D min vector: {asset['getBounds']()}"
assert any(a["getType"]() == "Voxel1Bit" for a in cadaver["project"]["getAssets"]()), "Expected Voxel1Bit in assets"
