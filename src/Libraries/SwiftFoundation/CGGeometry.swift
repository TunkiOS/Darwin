// CGGeometry.swift - the geometry conveniences for the CoreFoundation CGPoint, CGSize and CGRect, in the module every import reaches
// Copyright (c) 2026 The PureDarwin Project, SPDX-License-Identifier: MPL-2.0 OR BSD-2-Clause
import CoreFoundation

// CGFloat is Double here, the CoreGraphics module has no say in the Foundation build

extension CGPoint {
	public static let zero = CGPoint(x: 0, y: 0)

	public init(x: Int, y: Int) {
		self.init(x: Double(x), y: Double(y))
	}

}

extension CGSize {
	public static let zero = CGSize(width: 0, height: 0)

	public init(width: Int, height: Int) {
		self.init(width: Double(width), height: Double(height))
	}

}

extension CGRect {
	public static let zero = CGRect(origin: .zero, size: .zero)

	/// No rectangle, as CoreGraphics' CGRectNull: an infinite origin and no size.
	public static let null = CGRect(x: Double.infinity, y: Double.infinity, width: 0, height: 0)

	/// The whole plane, as CoreGraphics' CGRectInfinite.
	public static let infinite = CGRect(x: -Double.greatestFiniteMagnitude / 2, y: -Double.greatestFiniteMagnitude / 2,
		width: Double.greatestFiniteMagnitude, height: Double.greatestFiniteMagnitude)

	public var isNull: Bool { origin.x == .infinity || origin.y == .infinity }

	public init(x: Double, y: Double, width: Double, height: Double) {
		self.init(origin: CGPoint(x: x, y: y), size: CGSize(width: width, height: height))
	}


	public init(x: Int, y: Int, width: Int, height: Int) {
		self.init(x: Double(x), y: Double(y), width: Double(width), height: Double(height))
	}

	public var minX: Double { origin.x }
	public var minY: Double { origin.y }
	public var maxX: Double { origin.x + size.width }
	public var maxY: Double { origin.y + size.height }
	public var midX: Double { origin.x + size.width / 2 }
	public var midY: Double { origin.y + size.height / 2 }
	public var width: Double { size.width }
	public var height: Double { size.height }
}

// the rectangle arithmetic of CoreGraphics' CGRect functions: a null rectangle stays null, and sizes are taken
// as standardized, with no negative width or height
extension CGRect {
	/// The rectangle with its size made positive, its origin moved to keep the same area.
	public var standardized: CGRect {
		if isNull { return self }
		var r = self
		if r.size.width < 0 { r.origin.x += r.size.width; r.size.width = -r.size.width }
		if r.size.height < 0 { r.origin.y += r.size.height; r.size.height = -r.size.height }
		return r
	}

	/// Whether it's null or has no width or height.
	public var isEmpty: Bool { isNull || size.width == 0 || size.height == 0 }

	/// Whether it's CGRect.infinite.
	public var isInfinite: Bool { self == CGRect.infinite }

	/// The smallest rectangle with whole-number edges that holds this one.
	public var integral: CGRect {
		if isNull { return self }
		let r = standardized
		let x = r.minX.rounded(.down), y = r.minY.rounded(.down)
		return CGRect(x: x, y: y, width: r.maxX.rounded(.up) - x, height: r.maxY.rounded(.up) - y)
	}

	/// Moved in by dx on the left and right and dy at the top and bottom, or out for negative values; null when
	/// nothing is left.
	public func insetBy(dx: Double, dy: Double) -> CGRect {
		if isNull { return self }
		let r = standardized
		let width = r.size.width - 2 * dx, height = r.size.height - 2 * dy
		if width < 0 || height < 0 { return .null }
		return CGRect(x: r.origin.x + dx, y: r.origin.y + dy, width: width, height: height)
	}

	/// Moved by dx and dy.
	public func offsetBy(dx: Double, dy: Double) -> CGRect {
		if isNull { return self }
		let r = standardized
		return CGRect(x: r.origin.x + dx, y: r.origin.y + dy, width: r.size.width, height: r.size.height)
	}

	/// The smallest rectangle that holds both; a null one adds nothing.
	public func union(_ other: CGRect) -> CGRect {
		if isNull { return other }
		if other.isNull { return self }
		let a = standardized, b = other.standardized
		let x = Swift.min(a.minX, b.minX), y = Swift.min(a.minY, b.minY)
		return CGRect(x: x, y: y, width: Swift.max(a.maxX, b.maxX) - x, height: Swift.max(a.maxY, b.maxY) - y)
	}

	/// Where the two overlap, or null where they don't.
	public func intersection(_ other: CGRect) -> CGRect {
		if isNull || other.isNull { return .null }
		let a = standardized, b = other.standardized
		let x = Swift.max(a.minX, b.minX), y = Swift.max(a.minY, b.minY)
		let maxX = Swift.min(a.maxX, b.maxX), maxY = Swift.min(a.maxY, b.maxY)
		if maxX < x || maxY < y { return .null }
		return CGRect(x: x, y: y, width: maxX - x, height: maxY - y)
	}

	/// Whether the two overlap. Rectangles that only touch at an edge don't; one with no width or height does where
	/// it lies inside the other, its right and top edges left out.
	public func intersects(_ other: CGRect) -> Bool {
		if isNull || other.isNull { return false }
		let a = standardized, b = other.standardized
		func overlap(_ a0: Double, _ a1: Double, _ b0: Double, _ b1: Double) -> Bool {
			if a0 == a1 && b0 == b1 { return a0 == b0 }
			if b0 == b1 { return b0 >= a0 && b0 < a1 }
			if a0 == a1 { return a0 >= b0 && a0 < b1 }
			return Swift.max(a0, b0) < Swift.min(a1, b1)
		}
		return overlap(a.minX, a.maxX, b.minX, b.maxX) && overlap(a.minY, a.maxY, b.minY, b.maxY)
	}

	/// Whether the point lies inside, its left and bottom edges included and its right and top ones not.
	public func contains(_ point: CGPoint) -> Bool {
		if isNull { return false }
		let r = standardized
		return point.x >= r.minX && point.x < r.maxX && point.y >= r.minY && point.y < r.maxY
	}

	/// Whether the other rectangle lies wholly inside; a null one lies inside any.
	public func contains(_ other: CGRect) -> Bool {
		if other.isNull { return true }
		if isNull { return false }
		let a = standardized, b = other.standardized
		return b.minX >= a.minX && b.minY >= a.minY && b.maxX <= a.maxX && b.maxY <= a.maxY
	}
}

extension CGPoint: Hashable {
	public static func == (a: CGPoint, b: CGPoint) -> Bool { a.x == b.x && a.y == b.y }
	public func hash(into h: inout Hasher) { h.combine(x); h.combine(y) }
}

extension CGSize: Hashable {
	public static func == (a: CGSize, b: CGSize) -> Bool { a.width == b.width && a.height == b.height }
	public func hash(into h: inout Hasher) { h.combine(width); h.combine(height) }
}

extension CGRect: Hashable {
	public static func == (a: CGRect, b: CGRect) -> Bool { a.origin == b.origin && a.size == b.size }
	public func hash(into h: inout Hasher) { h.combine(origin); h.combine(size) }
}
