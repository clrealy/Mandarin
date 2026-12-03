// swift-tools-version: 5.9
import PackageDescription

let package = Package(
  name: "Mandarin",
  platforms: [.macOS(.v13)],
  products: [.executable(name: "Mandarin", targets: ["Mandarin"])],
  targets: [
    .target(name: "MandarinSystem"),
    .executableTarget(name: "Mandarin", dependencies: ["MandarinSystem"]),
    .testTarget(name: "MandarinSystemTests", dependencies: ["MandarinSystem"]),
  ]
)
