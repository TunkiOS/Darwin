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
