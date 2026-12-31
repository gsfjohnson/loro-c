//! Deletes three movable-list items and undoes it, 2000 times. On macOS 12
//! (x86_64) it aborts: "pointer being freed was not allocated".
use loro::{LoroDoc, UndoManager};

fn main() {
    // macOS's small-block allocator takes over after many allocations of one size.
    for _ in 0..2000 {
        let doc = LoroDoc::new();
        let list = doc.get_movable_list("list");
        for n in 0..4 {
            list.insert(n, "item").unwrap();
        }
        doc.commit();
        let mut undo = UndoManager::new(&doc);
        list.delete(0, 3).unwrap();
        doc.commit();
        undo.undo().unwrap(); // aborts here
        assert_eq!(list.len(), 4);
    }
    println!("no abort");
}
