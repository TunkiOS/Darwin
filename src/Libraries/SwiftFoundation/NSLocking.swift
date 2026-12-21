// Runs a closure while holding a lock, as Foundation's NSLocking does from
// macOS 13.
extension NSLocking {
    @_alwaysEmitIntoClient
    public func withLock<R>(_ body: () throws -> R) rethrows -> R {
        self.lock()
        defer { self.unlock() }
        return try body()
    }
}
