import XCTest

final class FocusReferenceTests: XCTestCase {
    func testRemoteFocus() throws {
        let app = XCUIApplication()
        app.launch()
        let remote = XCUIRemote.shared
        var trace: [String] = []
        @discardableResult
        func record(_ name: String, after button: XCUIRemote.Button? = nil, focusedLabel: String? = nil) -> String {
            if let button { remote.press(button) }
            // UIKit may select a tab from focus after the move has settled.
            Thread.sleep(forTimeInterval: 0.5)
            let description = app.debugDescription
            let focused = description.split(separator: "\n").filter { $0.contains("Focused") }
            trace.append("\(name)\n\(focused.joined(separator: "\n"))")
            if let focusedLabel {
                XCTAssertTrue(focused.contains { $0.contains("label: '\(focusedLabel)'") }, "\(name): \(focused)")
            }
            let screenshot = XCTAttachment(screenshot: app.screenshot())
            screenshot.name = name
            screenshot.lifetime = .keepAlways
            add(screenshot)
            return focused.first.map(String.init) ?? ""
        }

        func origin(_ focus: String) throws -> CGPoint {
            let origin = try XCTUnwrap(focus.components(separatedBy: "{{").dropFirst().first)
            let coordinates = origin.prefix { $0 != "}" }.split(separator: ",")
                .compactMap { Double($0.trimmingCharacters(in: .whitespaces)) }
            XCTAssertEqual(coordinates.count, 2, focus)
            return CGPoint(x: coordinates.first ?? 0, y: coordinates.last ?? 0)
        }

        record("00-initial", focusedLabel: "Browse")
        record("01-tab-right", after: .right, focusedLabel: "Library")
        record("02-tab-down", after: .down, focusedLabel: "Library 1")
        record("03-grid-up", after: .up, focusedLabel: "Library")
        record("04-tab-select", after: .select, focusedLabel: "Library 1")
        record("05-grid-right", after: .right, focusedLabel: "Library 2")
        record("06-grid-right", after: .right, focusedLabel: "Library 3")
        record("07-actions-up", after: .up, focusedLabel: "Actions")
        let open = try origin(record("08-open-menu", after: .select))
        let sort = try origin(record("09-menu-down", after: .down))
        XCTAssertGreaterThan(sort.y - open.y, 100, "Down skips Unavailable")
        let newest = try origin(record("10-submenu", after: .select))
        let oldest = try origin(record("11-submenu-down", after: .down))
        XCTAssertLessThan(newest.x, sort.x, "Submenu opens beside its parent")
        XCTAssertGreaterThan(oldest.y, newest.y)
        XCTAssertEqual(try origin(record("12-submenu-back", after: .menu)), sort)
        record("13-menu-back", after: .menu)
        record("14-actions-down", after: .down, focusedLabel: "Library 3")
        record("15-grid-down", after: .down, focusedLabel: "Library 6")
        record("16-grid-left", after: .left, focusedLabel: "Library 5")

        let focusTrace = XCTAttachment(string: trace.joined(separator: "\n\n"))
        focusTrace.name = "focus-trace"
        focusTrace.lifetime = .keepAlways
        add(focusTrace)
    }
}
