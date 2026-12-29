cadaver["execute"]({"type": "ClearProject", "version": 1})

assert cadaver["project"]["getAssetCount"]() == 0, f"Expected 0 assets, got: {cadaver['project']['getAssetCount']()}"
assert len(cadaver["project"]["getAssets"]()) == 0, f"Expected empty assets list, got: {cadaver['project']['getAssets']()}"
