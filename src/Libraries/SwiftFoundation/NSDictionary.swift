// NSDictionary literal support for PD's Foundation headers
@_exported import Foundation

extension NSDictionary : ExpressibleByDictionaryLiteral {
  public required convenience init(dictionaryLiteral elements: (Any, Any)...) {
    let keys = elements.map { $0.0 as AnyObject }
    let values = elements.map { $0.1 as AnyObject }
    self.init(objects: values as [AnyObject], forKeys: keys as [AnyObject])
  }
}

// Swift keys are any bridged value, as on macOS; the mutable dictionary's subscript sets and, with nil, removes.
// They're Objective-C members under their own selectors, so the mutable one can override the other
extension NSDictionary {
  @objc public subscript(key: Any) -> Any? {
    @objc(_pd_objectForKeyedSubscript:) get { return self.object(forKey: key as AnyObject) }
  }
}

extension NSMutableDictionary {
  @objc public override subscript(key: Any) -> Any? {
    @objc(_pd_objectForKeyedSubscript:) get { return self.object(forKey: key as AnyObject) }
    @objc(_pd_setObject:forKeyedSubscript:) set {
      if let newValue {
        self.setObject(newValue, forKey: key as AnyObject)
      } else {
        self.removeObject(forKey: key as AnyObject)
      }
    }
  }
}


extension NSDictionary: Sequence {
  final public class Iterator: IteratorProtocol {
    let dictionary: NSDictionary
    let keys: NSEnumerator
    init(_ d: NSDictionary) { dictionary = d; keys = d.keyEnumerator }
    public func next() -> (key: Any, value: Any)? {
      guard let k = keys.nextObject else { return nil }
      return (key: k, value: dictionary.object(forKey: k)!)
    }
  }

  public func makeIterator() -> Iterator { Iterator(self) }
}
