// Reads the MandarinGPU kext's `MandarinHost` dictionary from the I/O Registry.
#if canImport(IOKit)
  import Foundation
  import IOKit

  public enum HostRegistry {
    /// The PC Mandarin runs on, or nil on a Mac or a Mandarin that does not report it.
    public static func read() -> HostInventory? {
      let service = IOServiceGetMatchingService(kIOMainPortDefault, IOServiceMatching("MandarinGPU"))
      guard service != 0 else { return nil }
      defer { IOObjectRelease(service) }
      guard
        let value = IORegistryEntryCreateCFProperty(
          service, "MandarinHost" as CFString, kCFAllocatorDefault, 0)?
          .takeRetainedValue() as? [String: Any]
      else { return nil }
      return HostInventory(properties: value)
    }
  }
#endif
