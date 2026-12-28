#pragma once

// Declares how an async worker command accesses a required asset in GatedDatabase.
enum class AssetAccessMode
{
    SharedRead,
    ExclusiveWrite,
    SnapshotCopy
};
