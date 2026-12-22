// Prints the number and size of each large window of the process given, for screencapture -l.
import CoreGraphics
import Foundation
let pid = Int32(CommandLine.arguments[1])!
for w in CGWindowListCopyWindowInfo([.optionAll], kCGNullWindowID) as! [[String: Any]] where w[kCGWindowOwnerPID as String] as! Int32 == pid {
    let b = w[kCGWindowBounds as String] as! [String: Double]
    if b["Height"]! > 300 { print(w[kCGWindowNumber as String]!, b["Width"]!, b["Height"]!) }
}
