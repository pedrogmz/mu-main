#include "Core/Platform/UserFolder.h"

#include <emscripten/emscripten.h>

namespace Core::Platform
{

// The browser keeps the user folder in memory, mounted on IndexedDB by UserFilesIndexedDb.js, which loaded it before
// main: storing it hands the folder back to IndexedDB, in the background.
void TargetCommitUserFiles(const std::filesystem::path& /*folder*/)
{
    EM_ASM({ muStoreUserFiles(); });
}

} // namespace Core::Platform

// The page is hidden or going away (UserFilesIndexedDb.js): what was written since the last frame is stored now, also
// while the frames are paused.
extern "C" EMSCRIPTEN_KEEPALIVE void MuWebCommitUserFiles()
{
    Core::Platform::CommitUserFiles();
}
