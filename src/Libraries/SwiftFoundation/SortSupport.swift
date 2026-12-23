// SortSupport.swift - the string comparison swift-foundation's sort comparators call, done by NSString
// Copyright (c) 2026 The PureDarwin Project, SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause

@_spi(SwiftCorelibsFoundation) import FoundationEssentials

extension StringProtocol {
	// String.StandardComparator and String.Comparator compare with Essentials' option and result types, where
	// FoundationInternationalization would use ICU. A locale picks NSString's localized comparison in the user's locale:
	// the standard comparators only ask for the Finder's order, the plain localized one or the lexical one
	internal func _pdCompare<T: StringProtocol>(_ other: T, options: String.CompareOptions, locale: Locale?) -> ComparisonResult {
		let rhs = String(other)
		let result: NSComparisonResult
		if locale == nil {
			result = _ns.compare(rhs, options: NSString.CompareOptions(rawValue: UInt(options.rawValue)))
		} else if options.contains(.numeric) {
			result = _ns.localizedStandardCompare(rhs)
		} else if options.contains(.caseInsensitive) {
			result = _ns.localizedCaseInsensitiveCompare(rhs)
		} else {
			result = _ns.localizedCompare(rhs)
		}
		return ComparisonResult(rawValue: result.rawValue) ?? .orderedSame
	}
}

// The comparators also lean on helpers FoundationEssentials keeps in its package interface, which Foundation does not
// import: that interface also holds Essentials' stand-in Bundle, which would hide NSBundle. These are Foundation's own.

extension ComparisonResult {
	// the result as seen in the given order: reversing swaps ascending and descending
	internal func withOrder(_ order: SortOrder) -> ComparisonResult {
		guard order == .reverse else { return self }
		if self == .orderedAscending { return .orderedDescending }
		if self == .orderedDescending { return .orderedAscending }
		return self
	}
}

// any comparator, comparing values whose type it only knows at run time
internal struct AnySortComparator: SortComparator, Sendable {
	private var base: any SortComparator & Sendable

	internal init<Comparator: SortComparator & Sendable>(_ comparator: Comparator) {
		base = comparator
	}

	internal var order: SortOrder {
		get { base.order }
		set {
			func reordered<C: SortComparator & Sendable>(_ c: C) -> any SortComparator & Sendable {
				var c = c
				c.order = newValue
				return c
			}
			base = reordered(base)
		}
	}

	internal func compare(_ lhs: Any, _ rhs: Any) -> ComparisonResult {
		func compared<C: SortComparator>(_ c: C) -> ComparisonResult {
			c.compare(lhs as! C.Compared, rhs as! C.Compared)
		}
		return compared(base)
	}

	internal func hash(into hasher: inout Hasher) {
		hasher.combine(AnyHashable(base))
	}

	internal static func == (lhs: AnySortComparator, rhs: AnySortComparator) -> Bool {
		AnyHashable(lhs.base) == AnyHashable(rhs.base)
	}
}

// a comparator over optionals: nil comes before any value in forward order, the values compare by the base
internal struct OptionalComparator<Base: SortComparator>: SortComparator {
	private var base: Base

	internal init(_ base: Base) {
		self.base = base
	}

	internal var order: SortOrder {
		get { base.order }
		set { base.order = newValue }
	}

	internal func compare(_ lhs: Base.Compared?, _ rhs: Base.Compared?) -> ComparisonResult {
		switch (lhs, rhs) {
		case (nil, nil): return .orderedSame
		case (nil, _): return ComparisonResult.orderedAscending.withOrder(order)
		case (_, nil): return ComparisonResult.orderedDescending.withOrder(order)
		case let (l?, r?): return base.compare(l, r)
		}
	}
}

extension OptionalComparator: Sendable where Base: Sendable {}

extension KeyPath {
	// key paths are immutable and safe to share; the comparators store them as Sendable
	internal var _unsafeAssumeSendable: KeyPath<Root, Value> & Sendable {
		func cast<T, U>(_ value: T) -> U { value as! U }
		return cast(self) as KeyPath<Root, Value> & Sendable
	}
}
