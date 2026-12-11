// The browser's user folder (Core/Platform/UserFolder.h), linked with --pre-js by cmake/targets/web.cmake.
//
// SDL puts the folder under /libsdl (SDL_GetPrefPath), in the page's memory. This mounts /libsdl on IndexedDB and
// loads what an earlier visit stored before main runs, so the first read of config.ini already sees it. The game
// stores the folder after each frame that wrote into it (UserFilesIndexedDb.cpp), and when the page is hidden or
// closed. Without IndexedDB (a private window, blocked storage) the folder stays in memory: the client starts with
// its defaults and keeps the changes until the page goes away.

var muUserFilesMount = "/libsdl";
var muUserFilesRunDependency = "mu-user-files";
var muUserFiles = { loaded: false, storing: false, storeAgain: false };

function muStoreUserFiles() {
  if (!muUserFiles.loaded) {
    return;
  }
  // One store at a time: a write during a store is stored right after it.
  if (muUserFiles.storing) {
    muUserFiles.storeAgain = true;
    return;
  }
  muUserFiles.storing = true;
  FS.syncfs(false, function (error) {
    muUserFiles.storing = false;
    if (error) {
      err("User files: storing them in IndexedDB failed: " + error);
    }
    if (muUserFiles.storeAgain) {
      muUserFiles.storeAgain = false;
      muStoreUserFiles();
    }
  });
}

function muLoadUserFiles() {
  addRunDependency(muUserFilesRunDependency);
  var finish = function (error) {
    if (error) {
      err("User files: IndexedDB is not available, the settings last only this visit: " + error);
    } else {
      muUserFiles.loaded = true;
    }
    removeRunDependency(muUserFilesRunDependency);
  };
  try {
    FS.mkdir(muUserFilesMount);
    FS.mount(IDBFS, {}, muUserFilesMount);
    FS.syncfs(true, finish);
  } catch (error) {
    finish(error);
  }
}

function muCommitUserFilesNow() {
  if (runtimeInitialized && Module["_MuWebCommitUserFiles"]) {
    Module["_MuWebCommitUserFiles"]();
  }
}

Module["preRun"] = [].concat(Module["preRun"] || []);
Module["preRun"].push(muLoadUserFiles);

if (typeof window !== "undefined") {
  window.addEventListener("pagehide", muCommitUserFilesNow);
  document.addEventListener("visibilitychange", function () {
    if (document.visibilityState === "hidden") {
      muCommitUserFilesNow();
    }
  });
}
