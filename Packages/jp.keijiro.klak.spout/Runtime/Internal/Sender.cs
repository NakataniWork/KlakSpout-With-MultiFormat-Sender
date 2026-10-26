using UnityEngine;
using UnityEngine.Experimental.Rendering;
using System.Runtime.InteropServices;
using IntPtr = System.IntPtr;

namespace Klak.Spout {

//
// Wrapper class for sender instances on the native plugin side
//
sealed class Sender : System.IDisposable
{
    #region Private objects

    IntPtr _plugin;
    EventKicker _event;

    // The shared texture on the plugin side is fixed to these at creation.
    int _width;
    int _height;
    GraphicsFormat _format;

    #endregion

    #region Object lifecycle

    public Sender(string target, Texture texture)
    {
        _width = texture.width;
        _height = texture.height;
        _format = texture.graphicsFormat;

        // Plugin object allocation
        _plugin = Plugin.CreateSender(target, _width, _height, FormatUtil.FromGraphicsFormat(_format));
        if (_plugin == IntPtr.Zero) return;

        // Event kicker (heap block for interop communication)
        _event = new EventKicker
          (new EventData(_plugin, texture.GetNativeTexturePtr()));

        // Initial update event
        _event.IssuePluginEvent(EventID.UpdateSender);
    }

    public void Dispose()
    {
        if (_plugin != IntPtr.Zero)
        {
            // Isssue the closer event to destroy the plugin object from the
            // render thread.
            _event.IssuePluginEvent(EventID.CloseSender);

            // Event kicker (interop memory) deallocation:
            // The close event above will refer to the block from the render
            // thread, so we actually can't free the memory here. To avoid this
            // problem, EventKicker uses MemoryPool to delay the memory
            // deallocation until the render thread has processed the event.
            _event.Dispose();

            _plugin = IntPtr.Zero;
        }
    }

    public bool IsCompatible(Texture texture)
      => texture.width == _width && texture.height == _height && texture.graphicsFormat == _format;

    #endregion

    #region Frame update method

    public void Update()
      => _event?.IssuePluginEvent(EventID.UpdateSender);

    #endregion
}

} // namespace Klak.Spout
