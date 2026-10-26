using UnityEngine;
using UnityEngine.LowLevel;
using UnityEngine.Rendering;
using System.Collections.Generic;
using System.Linq;
using System.Runtime.InteropServices;

namespace Klak.Spout {

//
// "Memory pool" class without actual memory pool functionality
// At the moment, it only provides the delayed destruction method.
//
static class MemoryPool
{
    #region Public method

    public static void FreeDelayed(GCHandle gch)
      => _toBeFreed.Enqueue((gch, AsyncGPUReadback.Request(Texture2D.whiteTexture)));

    #endregion

    #region Delayed destruction

    // A readback request is processed after the plugin events issued before
    // it, so its completion means the render thread has processed the close
    // event.
    static Queue<(GCHandle handle, AsyncGPUReadbackRequest fence)> _toBeFreed
      = new Queue<(GCHandle, AsyncGPUReadbackRequest)>();

    static void OnEndOfFrame()
    {
        while (_toBeFreed.Count > 0)
        {
            var fence = _toBeFreed.Peek().fence;
            fence.Update();
            if (!fence.done) break;
            _toBeFreed.Dequeue().handle.Free();
        }
    }

    #endregion

    #region PlayerLoopSystem implementation

    static MemoryPool()
    {
        InsertPlayerLoopSystem();

    #if UNITY_EDITOR
        // We use not only PlayerLoopSystem but also the
        // EditorApplication.update callback because the PlayerLoop events are
        // not invoked in the edit mode.
        UnityEditor.EditorApplication.update += OnEndOfFrame;
    #endif
    }

    static void InsertPlayerLoopSystem()
    {
        var customSystem = new PlayerLoopSystem()
          { type = typeof(MemoryPool), updateDelegate = OnEndOfFrame };

        var playerLoop = PlayerLoop.GetCurrentPlayerLoop();

        for (var i = 0; i < playerLoop.subSystemList.Length; i++)
        {
            ref var phase = ref playerLoop.subSystemList[i];
            if (phase.type == typeof(UnityEngine.PlayerLoop.PostLateUpdate))
            {
                phase.subSystemList = phase.subSystemList
                  .Concat(new [] { customSystem }).ToArray();
                break;
            }
        }

        PlayerLoop.SetPlayerLoop(playerLoop);
    }

    #endregion
}

} // namespace Klak.Spout
