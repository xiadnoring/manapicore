#pragma once

/** @file manapicore/rt/ManapiRt.hpp — umbrella: runtime, coroutines, timers, tokens */

#include <manapicore/rt/ManapiFuture.hpp>
#include <manapicore/rt/ManapiRuntime.hpp>
#include <manapicore/rt/ManapiEventLoop.hpp>
#include <manapicore/rt/ManapiEvCallbacks.hpp>
#include <manapicore/rt/ManapiEventStructures.hpp>
#include <manapicore/rt/ManapiTimerPool.hpp>
#include <manapicore/rt/ManapiTimer.hpp>
#include <manapicore/rt/ManapiThreadPool.hpp>
#include <manapicore/rt/ManapiProcess.hpp>
#include <manapicore/rt/ManapiStopToken.hpp>
#include <manapicore/rt/ManapiCancelToken.hpp>
#include <manapicore/rt/ManapiEasyCancelToken.hpp>
#include <manapicore/rt/ManapiMutex.hpp>
#include <manapicore/rt/ManapiChannel.hpp>
#include <manapicore/rt/ManapiChain.hpp>
#include <manapicore/rt/ManapiPromise.hpp>
#include <manapicore/rt/ManapiFunction.hpp>
#include <manapicore/rt/ManapiParallelRun.hpp>
#include <manapicore/rt/ManapiSocket.hpp>
#include <manapicore/rt/ManapiThreadsMutex.hpp>
#include <manapicore/rt/ManapiBeforeDelete.hpp>
#include <manapicore/rt/ManapiRef.hpp>
#include <manapicore/rt/ManapiScopePtr.hpp>
#include <manapicore/rt/ManapiSteadyTimer.hpp>
