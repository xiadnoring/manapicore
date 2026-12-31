#!/usr/bin/env python3
"""Rewrite #include paths after the include/manapicore restructure."""
import os, re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

MAP = {
    "ManapiErrors.hpp": "manapicore/ManapiErrors.hpp",
    "ManapiUtils.hpp": "manapicore/ManapiUtils.hpp",
    "ManapiVersions.hpp": "manapicore/ManapiVersions.hpp",
    "ManapiTime.hpp": "manapicore/ManapiTime.hpp",
    "ManapiAsync.hpp": "manapicore/rt/ManapiFuture.hpp",
    "ManapiContext.hpp": "manapicore/rt/ManapiRuntime.hpp",
    "ManapiEventLoop.hpp": "manapicore/rt/ManapiEventLoop.hpp",
    "ManapiEventStructures.hpp": "manapicore/rt/ManapiEventStructures.hpp",
    "ManapiTimerPool.hpp": "manapicore/rt/ManapiTimerPool.hpp",
    "ManapiTimerObject.hpp": "manapicore/rt/ManapiTimer.hpp",
    "ManapiThreadPool.hpp": "manapicore/rt/ManapiThreadPool.hpp",
    "ManapiProcess.hpp": "manapicore/rt/ManapiProcess.hpp",
    "ManapiStopToken.hpp": "manapicore/rt/ManapiStopToken.hpp",
    "ManapiCancelToken.hpp": "manapicore/rt/ManapiCancelToken.hpp",
    "ManapiEasyCancelToken.hpp": "manapicore/rt/ManapiEasyCancelToken.hpp",
    "ManapiMutex.hpp": "manapicore/rt/ManapiMutex.hpp",
    "ManapiChannel.hpp": "manapicore/rt/ManapiChannel.hpp",
    "ManapiChain.hpp": "manapicore/rt/ManapiChain.hpp",
    "ManapiPromise.hpp": "manapicore/rt/ManapiPromise.hpp",
    "ManapiFunction.hpp": "manapicore/rt/ManapiFunction.hpp",
    "ManapiParallelRun.hpp": "manapicore/rt/ManapiParallelRun.hpp",
    "ManapiSocket.hpp": "manapicore/rt/ManapiSocket.hpp",
    "ManapiThreadsMutex.hpp": "manapicore/rt/ManapiThreadsMutex.hpp",
    "ManapiBeforeDelete.hpp": "manapicore/rt/ManapiBeforeDelete.hpp",
    "ManapiRef.hpp": "manapicore/rt/ManapiRef.hpp",
    "ManapiScopePtr.hpp": "manapicore/rt/ManapiScopePtr.hpp",
    "ManapiTimer.hpp": "manapicore/rt/ManapiSteadyTimer.hpp",
    "ManapiSlice.hpp": "manapicore/mem/ManapiSlice.hpp",
    "ManapiBuffer.hpp": "manapicore/mem/ManapiBuffer.hpp",
    "ManapiMemoryPool.hpp": "manapicore/mem/ManapiAllocator.hpp",
    "ManapiJson.hpp": "manapicore/json/ManapiJson.hpp",
    "ManapiJsonBuilder.hpp": "manapicore/json/ManapiJsonBuilder.hpp",
    "ManapiJsonInternal.hpp": "manapicore/json/ManapiJsonInternal.hpp",
    "ManapiJsonMask.hpp": "manapicore/json/ManapiJsonMask.hpp",
    "ManapiString.hpp": "manapicore/text/ManapiString.hpp",
    "ManapiBase64.hpp": "manapicore/text/ManapiBase64.hpp",
    "ManapiMath.hpp": "manapicore/num/ManapiMath.hpp",
    "ManapiBigint.hpp": "manapicore/num/ManapiBigint.hpp",
    "ManapiInt.hpp": "manapicore/num/ManapiInt.hpp",
    "ManapiFilesystem.hpp": "manapicore/io/ManapiFilesystem.hpp",
    "ManapiFileStream.hpp": "manapicore/io/ManapiFileStream.hpp",
    "ManapiFetch.hpp": "manapicore/io/ManapiHttpClient.hpp",
    "ManapiFetch2.hpp": "manapicore/io/ManapiHttpClient2.hpp",
    "ManapiDns.hpp": "manapicore/io/ManapiDns.hpp",
    "ManapiBaseHttp.hpp": "manapicore/io/http/ManapiBaseHttp.hpp",
    "ManapiFileTransferInfo.hpp": "manapicore/io/http/ManapiFileTransferInfo.hpp",
    "ManapiFormData.hpp": "manapicore/io/http/ManapiFormData.hpp",
    "ManapiHttpConfig.hpp": "manapicore/io/http/ManapiHttpConfig.hpp",
    "ManapiHttpCtx.hpp": "manapicore/io/http/ManapiHttpCtx.hpp",
    "ManapiHttpMime.hpp": "manapicore/io/http/ManapiHttpMime.hpp",
    "ManapiHttpPool.hpp": "manapicore/io/http/ManapiHttpPool.hpp",
    "ManapiHttpRequest.hpp": "manapicore/io/http/ManapiHttpRequest.hpp",
    "ManapiHttpResponse.hpp": "manapicore/io/http/ManapiHttpResponse.hpp",
    "ManapiHttpTypes.hpp": "manapicore/io/http/ManapiHttpTypes.hpp",
    "ManapiHttpUtils.hpp": "manapicore/io/http/ManapiHttpUtils.hpp",
    "ManapiURLDecodeStream.hpp": "manapicore/io/http/ManapiURLDecodeStream.hpp",
    "ManapiURLParams.hpp": "manapicore/io/http/ManapiURLParams.hpp",
    "ManapiHttp.hpp": "manapicore/io/ManapiHttp.hpp",
    "ManapiDebug.hpp": "manapicore/log/ManapiDebug.hpp",
    "ManapiLogger.hpp": "manapicore/log/ManapiLogger.hpp",
    "ManapiInitTools.hpp": "manapicore/log/ManapiInitTools.hpp",
    "ManapiGrpc.hpp": "manapicore/ext/ManapiGrpc.hpp",
    "ManapiAEAD.hpp": "manapicore/crypto/ManapiAEAD.hpp",
    "ManapiAES.hpp": "manapicore/crypto/ManapiAES.hpp",
    "ManapiCryptoUtils.hpp": "manapicore/crypto/ManapiCryptoUtils.hpp",
    "ManapiHKDF.hpp": "manapicore/crypto/ManapiHKDF.hpp",
}

INTERNAL = re.compile(r'(#\s*include\s*")(\.{1,2}/)?include/([^"]+)(")')
INC = re.compile(r'(#\s*include\s*)"([^"]+)"')

def process(path):
    with open(path, encoding="utf-8", errors="replace") as f:
        text = f.read()
    orig = text
    # 1) internal includes: ".../include/xxx" -> ".../detail/xxx"
    text = INTERNAL.sub(lambda m: m.group(1) + (m.group(2) or "") + "detail/" + m.group(3) + m.group(4), text)
    # 2) public includes by basename -> <manapicore/...>
    def repl(m):
        base = os.path.basename(m.group(2))
        new = MAP.get(base)
        return m.group(1) + "<" + new + ">" if new else m.group(0)
    text = INC.sub(repl, text)
    if text != orig:
        with open(path, "w", encoding="utf-8") as f:
            f.write(text)
        return True
    return False

changed = 0
SKIP = ("cmake-build-", "docs", "old", "venv", "libuv", ".git", "preprocess",
        "package", "conan", "test_package", "Testing")
for dirpath, dirnames, filenames in os.walk(ROOT):
    rel = os.path.relpath(dirpath, ROOT)
    if rel.split(os.sep)[0].startswith(SKIP):
        dirnames[:] = []
        continue
    for fn in filenames:
        if fn.endswith((".hpp", ".cpp", ".ipp", ".cppm", ".h")):
            if process(os.path.join(dirpath, fn)):
                changed += 1
print(f"rewritten {changed} files")
