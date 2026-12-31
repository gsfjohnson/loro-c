// Exercises UndoManager: record_new_checkpoint / undo / redo / counts /
// can_undo / can_redo / pause / resume / is_paused.
#include "test_helpers.hpp"

using namespace loro_test;

namespace {

bool run_pause();
bool run_noop_steps();
bool run_many_list_undos();

bool run() {
    auto doc = loro::LoroDoc::init();
    doc->set_peer_id(1);
    auto undo = loro::UndoManager::init(doc);

    auto text = doc->get_text(root("body"));

    text->insert(0, "hello");
    doc->commit();
    undo->record_new_checkpoint();

    text->insert(text->len_unicode(), " world");
    doc->commit();
    undo->record_new_checkpoint();

    if (text->to_string() != "hello world") {
        return fail("expected 'hello world' before undo");
    }

    if (!undo->can_undo()) return fail("can_undo should be true");
    if (undo->undo_count() < 1) return fail("undo_count should be >= 1");

    if (!undo->undo()) return fail("undo() returned false");
    if (text->to_string() != "hello") {
        return fail("after first undo, text should be 'hello'");
    }

    if (!undo->can_redo()) return fail("can_redo should be true after undo");
    if (!undo->redo()) return fail("redo() returned false");
    if (text->to_string() != "hello world") {
        return fail("after redo, text should be 'hello world'");
    }

    undo->set_max_undo_steps(50);
    return run_pause();
}

// pause()/resume()/is_paused(), mirroring loro's undo_test.rs
// (undo_while_paused_does_not_leak_processing_flag,
// paused_local_edits_are_not_folded_into_next_undo).
bool run_pause() {
    auto doc = loro::LoroDoc::init();
    doc->set_peer_id(1);
    auto undo = loro::UndoManager::init(doc);
    auto text = doc->get_text(root("text"));

    if (undo->is_paused()) return fail("fresh manager should not be paused");

    text->insert(0, "A");
    doc->commit();

    // undo() is a no-op while paused and must not wedge the manager
    undo->pause();
    if (!undo->is_paused()) return fail("is_paused should be true after pause");
    if (undo->undo()) return fail("undo() while paused should return false");
    if (text->to_string() != "A") return fail("undo while paused changed the text");

    // a local edit while paused is not recorded as its own step...
    text->insert(1, "B");
    doc->commit();
    undo->resume();
    if (undo->is_paused()) return fail("is_paused should be false after resume");

    // ...nor folded into the next recorded one
    text->insert(2, "C");
    doc->commit();
    if (text->to_string() != "ABC") return fail("expected 'ABC'");
    if (!undo->undo()) return fail("undo of 'C' returned false");
    if (text->to_string() != "AB") return fail("first undo should leave 'AB'");
    if (!undo->undo()) return fail("undo of 'A' returned false");
    if (text->to_string() != "B") return fail("second undo should leave 'B'");
    if (undo->can_undo()) return fail("the paused edit must not be undoable");
    return run_noop_steps();
}

// Records "prior" in the map, then "a" and "b" in the text, each as its own undo step, and
// imports another peer's deletion of "ab", so undoing either insert has nothing left to do.
struct NoopSteps {
    std::shared_ptr<loro::LoroDoc> doc = loro::LoroDoc::init();
    std::shared_ptr<loro::UndoManager> undo;
    std::shared_ptr<loro::LoroMap> map;

    explicit NoopSteps(bool with_prior) {
        doc->set_peer_id(1);
        undo = loro::UndoManager::init(doc);
        undo->set_merge_interval(0);
        map = doc->get_map(root("map"));
        if (with_prior) {
            map->insert("prior", i64_value(42));
            doc->commit();
        }
        auto text = doc->get_text(root("text"));
        text->insert(0, "a");
        doc->commit();
        text->insert(1, "b");
        doc->commit();

        auto other = loro::LoroDoc::init();
        other->import(doc->export_snapshot());
        other->set_peer_id(2);
        other->get_text(root("text"))->delete_(0, 2);
        other->commit();
        doc->import(other->export_updates(loro::VersionVector::init()));
    }
};

// Since loro 1.20 one undo() drops the steps that remote edits left without effect and performs
// the first one that has an effect; it returns false when there is none.
bool run_noop_steps() {
    NoopSteps steps(/*with_prior=*/true);
    if (steps.undo->undo_count() != 3) return fail("expected three undo steps");
    if (!steps.undo->undo()) return fail("undo should skip the no-op steps and undo 'prior'");
    if (steps.map->len() != 0) return fail("undo of 'prior' did not remove it");
    if (steps.undo->can_undo()) return fail("all steps should be consumed");
    if (steps.undo->redo_count() != 1) return fail("skipped steps must not be redoable");
    if (steps.undo->undo()) return fail("undo on an empty stack should return false");
    if (!steps.undo->redo()) return fail("redo of 'prior' should change the doc");
    if (steps.map->len() != 1) return fail("redo did not restore 'prior'");

    NoopSteps only_noops(/*with_prior=*/false);
    if (!only_noops.undo->can_undo()) return fail("can_undo should count no-op steps");
    if (only_noops.undo->undo()) return fail("undo of only no-op steps should return false");
    if (only_noops.undo->can_undo()) return fail("undo should have dropped the no-op steps");
    if (only_noops.undo->can_redo()) return fail("dropped steps must not be redoable");
    return run_many_list_undos();
}

// On macOS 12 (x86_64) this aborted in free() without loro-c-api/src/macos_alloc.rs. It takes many
// documents: macOS's small-block allocator takes over after many allocations of one size.
bool run_many_list_undos() {
    for (int i = 0; i < 2000; ++i) {
        auto doc = loro::LoroDoc::init();
        auto list = doc->get_movable_list(root("list"));
        for (uint32_t n = 0; n < 4; ++n) list->insert(n, i64_value(n));
        doc->commit();
        auto undo = loro::UndoManager::init(doc);
        list->delete_(0, 3);
        doc->commit();
        if (!undo->undo()) return fail("undo of a list deletion returned false");
        if (list->len() != 4) return fail("undo did not bring the list items back");
    }
    return true;
}

} // namespace

LORO_TEST_MAIN(run)
