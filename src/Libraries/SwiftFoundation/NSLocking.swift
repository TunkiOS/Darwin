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

// the locks guard themselves, and macOS marks them safe to share between tasks
extension NSLock: @unchecked Sendable {}
extension NSRecursiveLock: @unchecked Sendable {}
extension NSCondition: @unchecked Sendable {}
extension NSConditionLock: @unchecked Sendable {}
