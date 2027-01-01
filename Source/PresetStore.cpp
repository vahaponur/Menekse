#include "PresetStore.h"

namespace { juce::File& testDir() { static juce::File f; return f; } }

juce::File PresetStore::dataDir()
{
    if (testDir() != juce::File()) return testDir();
    const auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);      // ~/Library, %APPDATA% or ~/.config
   #if JUCE_MAC
    return base.getChildFile ("Application Support/Asynced Labs/Menekse");
   #else
    return base.getChildFile ("Asynced Labs").getChildFile ("Menekse");
   #endif
}
void PresetStore::setDataDirForTests (const juce::File& f) { testDir() = f; }

juce::File PresetStore::folder (Kind k)
{
    static const char* n[] { "Presets", "Synthesis", "Calibration", "Reverb", "EQ", "Delay", "Chorus", "Limiter", "Patterns", "Arp Patterns", "Randomizer" };
    return dataDir().getChildFile (n[(int) k]);
}

PresetStore::PresetStore()
{
    favorites.addLines (dataDir().getChildFile ("favorites.txt").loadFileAsString());
    favorites.removeEmptyStrings();
    if (auto xml = juce::XmlDocument::parse (dataDir().getChildFile ("tags.xml"))) { auto t = juce::ValueTree::fromXml (*xml); if (t.hasType ("TAGS")) tagFile = t; }
    for (int k = 0; k < numKinds; ++k) rescan ((Kind) k);
}

void PresetStore::rescan (Kind k)
{
    auto& list = lists[(int) k];
    list.clear();
    auto addFactory = [&] (const juce::String& name, int index, const juce::StringArray& tags, const juce::String& desc)
    { Entry e; e.kind = k; e.name = name; e.index = index; e.tags = tags; e.author = "Asynced Labs"; e.description = desc; list.push_back (std::move (e)); };

    if (k == Kind::Scene || k == Kind::Synth)
    {
        auto& f = getFactoryPresets();
        for (int i = 0; i < (int) f.size(); ++i)
        {
            auto tags = sceneTags (f[(size_t) i]);
            if (k == Kind::Synth) for (int t = tags.size(); --t >= 0;) if (tags[t].startsWith ("Mode/") || tags[t].startsWith ("Tempo/")) tags.remove (t);
            addFactory (f[(size_t) i].name, i, tags, k == Kind::Scene ? f[(size_t) i].type + " for " + f[(size_t) i].style + ", made at " + juce::String (juce::roundToInt (f[(size_t) i].bpm)) + " BPM."
                                                                      : "The sound of the scene with the same name.");
        }
    }
    else if (k == Kind::SeqPattern || k == Kind::ArpPattern)
    {
        auto& lib = getPatternLibrary();
        for (int i = 0; i < (int) lib.size(); ++i) if (lib[(size_t) i].arp == (k == Kind::ArpPattern)) addFactory (lib[(size_t) i].name, i, patternTags (lib[(size_t) i]), {});
    }
    else
    {
        auto& u = getUnitPresets (k);
        for (int i = 0; i < (int) u.size(); ++i) addFactory (u[(size_t) i].name, i, u[(size_t) i].tags, {});
    }

    // groups the factory content uses, in order of appearance
    auto& fg = factoryGroups[(int) k];
    if (fg.empty())
        for (auto& e : list) for (auto& t : e.tags)
        {
            const auto g = t.upToFirstOccurrenceOf ("/", false, false), n = t.fromFirstOccurrenceOf ("/", false, false);
            auto it = std::find_if (fg.begin(), fg.end(), [&g] (const Group& x) { return x.name == g; });
            if (it == fg.end()) { fg.push_back ({ g, {}, false, {} }); it = fg.end() - 1; }
            it->tags.addIfNotAlreadyThere (n);
        }

    // the user's extra tags on factory content
    if (auto node = kindNode (k, false); node.isValid())
        for (auto c : node)
            if (c.hasType ("F")) for (auto& e : list) if (e.name == c["name"].toString()) { e.tags.addArray (juce::StringArray::fromLines (c["tags"].toString())); e.tags.removeEmptyStrings(); e.tags.removeDuplicates (false); }

    auto files = folder (k).findChildFiles (juce::File::findFiles, false, "*" + extension (k));
    files.sort();
    for (auto& f : files)
    {
        Entry e; e.kind = k; e.factory = false; e.file = f; e.name = f.getFileNameWithoutExtension();
        if (auto xml = juce::XmlDocument::parse (f))
        {
            e.tags = juce::StringArray::fromLines (xml->getStringAttribute ("tags")); e.tags.removeEmptyStrings();
            e.author = xml->getStringAttribute ("author"); e.description = xml->getStringAttribute ("description");
            list.push_back (std::move (e));
        }
    }
}

const PresetStore::Entry* PresetStore::find (Kind k, const juce::String& name, bool factoryToo) const
{
    const Entry* hit = nullptr;
    for (auto& e : lists[(int) k]) if (e.name == name && (factoryToo || ! e.factory)) { hit = &e; if (! e.factory) return hit; }
    return hit;
}

// ---- files -----------------------------------------------------------------------------------------------
juce::ValueTree PresetStore::read (const juce::File& f)
{
    if (auto xml = juce::XmlDocument::parse (f)) return juce::ValueTree::fromXml (*xml);
    return {};
}

Kind PresetStore::kindOf (const juce::ValueTree& body)
{
    if (body.hasProperty ("kind")) return (Kind) juce::jlimit (0, numKinds - 1, (int) body["kind"]);
    return body.isValid() ? Kind::Scene : Kind::count;
}

bool PresetStore::save (Kind k, const juce::String& name, juce::ValueTree body, const juce::StringArray& tags, const juce::String& author, const juce::String& description)
{
    const auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty() || ! body.isValid()) return false;
    body.setProperty ("kind", (int) k, nullptr);
    body.setProperty (k == Kind::Scene ? "presetName" : "name", clean, nullptr);
    body.setProperty ("tags", tags.joinIntoString ("\n"), nullptr);
    body.setProperty ("author", author, nullptr);
    body.setProperty ("description", description, nullptr);
    folder (k).createDirectory();
    auto xml = body.createXml();
    const bool ok = xml != nullptr && xml->writeTo (folder (k).getChildFile (clean + extension (k)));
    rescan (k);
    return ok;
}

bool PresetStore::rename (const Entry& e, const juce::String& newName)
{
    const auto clean = juce::File::createLegalFileName (newName.trim());
    if (e.factory || clean.isEmpty() || clean == e.name) return false;
    auto target = folder (e.kind).getChildFile (clean + extension (e.kind));
    if (target.existsAsFile()) return false;
    const bool fav = isFavorite (e); const Entry old = e;
    if (! e.file.moveFileTo (target)) return false;
    if (fav) { setFavorite (old, false); Entry n = old; n.name = clean; setFavorite (n, true); }
    rescan (old.kind);
    return true;
}

void PresetStore::remove (const Entry& e)
{
    if (e.factory) return;
    const Kind k = e.kind; const Entry old = e;
    setFavorite (old, false);
    old.file.moveToTrash();
    rescan (k);
}

int PresetStore::importFiles (const juce::StringArray& files, juce::StringArray& problems)
{
    int n = 0;
    for (auto& path : files)
    {
        const juce::File f (path);
        const auto body = read (f);
        const Kind k = kindOf (body);
        if (k == Kind::count || ! (body.hasType ("MENEKSE") || body.hasType ("MNK"))) { problems.add (f.getFileName()); continue; }
        folder (k).createDirectory();
        auto target = folder (k).getChildFile (f.getFileNameWithoutExtension() + extension (k));
        if (target != f)
        {
            target = target.getNonexistentSibling();
            if (! f.copyFileTo (target)) { problems.add (f.getFileName()); continue; }
        }
        rescan (k); ++n;
    }
    return n;
}

// ---- metadata -----------------------------------------------------------------------------------------------
static void setFileAttribute (const juce::File& f, const char* key, const juce::String& v)
{
    if (auto xml = juce::XmlDocument::parse (f)) { xml->setAttribute (key, v); xml->writeTo (f); }
}

void PresetStore::setTags (const Entry& e, const juce::StringArray& tags)
{
    const Kind k = e.kind; const Entry old = e;
    if (! old.factory) setFileAttribute (old.file, "tags", tags.joinIntoString ("\n"));
    else
    {
        // factory tags stay; only what the user added is stored
        juce::StringArray extra;
        auto isFactoryTag = [&] (const juce::String& t) { for (auto& g : factoryGroups[(int) k]) if (t.startsWith (g.name + "/") && g.tags.contains (t.fromFirstOccurrenceOf ("/", false, false))) return true; return false; };
        for (auto& t : tags) if (! isFactoryTag (t)) extra.add (t);
        auto node = kindNode (k, true);
        juce::ValueTree c; for (auto x : node) if (x.hasType ("F") && x["name"].toString() == old.name) c = x;
        if (! c.isValid()) { c = juce::ValueTree ("F"); c.setProperty ("name", old.name, nullptr); node.appendChild (c, nullptr); }
        if (extra.isEmpty()) node.removeChild (c, nullptr); else c.setProperty ("tags", extra.joinIntoString ("\n"), nullptr);
        saveTagFile();
    }
    rescan (k);
}
void PresetStore::setAuthor (const Entry& e, const juce::String& a) { if (e.factory) return; const Kind k = e.kind; setFileAttribute (juce::File (e.file), "author", a); rescan (k); }
void PresetStore::setDescription (const Entry& e, const juce::String& d) { if (e.factory) return; const Kind k = e.kind; setFileAttribute (juce::File (e.file), "description", d); rescan (k); }

void PresetStore::setFavorite (const Entry& e, bool on)
{
    const auto key = favKey (e);
    if (on == favorites.contains (key)) return;
    if (on) favorites.add (key); else favorites.removeString (key);
    dataDir().createDirectory();
    dataDir().getChildFile ("favorites.txt").replaceWithText (favorites.joinIntoString ("\n"));
}

// ---- groups and tags ----------------------------------------------------------------------------------------
juce::ValueTree PresetStore::kindNode (Kind k, bool create)
{
    for (auto c : tagFile) if (c.hasType ("KIND") && c["name"].toString() == kindName (k)) return c;
    if (! create) return {};
    juce::ValueTree n ("KIND"); n.setProperty ("name", kindName (k), nullptr); tagFile.appendChild (n, nullptr);
    return n;
}

void PresetStore::saveTagFile() const
{
    dataDir().createDirectory();
    if (auto xml = tagFile.createXml()) xml->writeTo (dataDir().getChildFile ("tags.xml"));
}

std::vector<PresetStore::Group> PresetStore::groups (Kind k) const
{
    auto out = factoryGroups[(int) k];
    auto node = const_cast<PresetStore*> (this)->kindNode (k, false);
    auto addTo = [&out] (const juce::String& g, const juce::String& t)
    {
        auto it = std::find_if (out.begin(), out.end(), [&g] (const Group& x) { return x.name == g; });
        if (it == out.end()) { out.push_back ({ g, {}, true, {} }); it = out.end() - 1; }
        if (t.isNotEmpty() && ! it->tags.contains (t)) { it->tags.add (t); it->customTags.add (t); }
    };
    if (node.isValid())
        for (auto c : node)
            if (c.hasType ("G"))
            {
                addTo (c["name"].toString(), {});
                for (auto& t : juce::StringArray::fromLines (c["tags"].toString())) if (t.isNotEmpty()) addTo (c["name"].toString(), t);
            }
    for (auto& e : lists[(int) k]) for (auto& t : e.tags) addTo (t.containsChar ('/') ? t.upToFirstOccurrenceOf ("/", false, false) : juce::String ("Unassigned"), t.containsChar ('/') ? t.fromFirstOccurrenceOf ("/", false, false) : t);
    return out;
}

void PresetStore::addGroup (Kind k, const juce::String& name)
{
    const auto g = name.trim().removeCharacters ("/\n");
    if (g.isEmpty()) return;
    for (auto& x : groups (k)) if (x.name == g) return;
    juce::ValueTree n ("G"); n.setProperty ("name", g, nullptr); n.setProperty ("tags", "", nullptr);
    kindNode (k, true).appendChild (n, nullptr);
    saveTagFile();
}

void PresetStore::addTag (Kind k, const juce::String& group, const juce::String& tag)
{
    const auto t = tag.trim().removeCharacters ("/\n");
    if (t.isEmpty()) return;
    auto node = kindNode (k, true);
    juce::ValueTree g; for (auto c : node) if (c.hasType ("G") && c["name"].toString() == group) g = c;
    if (! g.isValid()) { g = juce::ValueTree ("G"); g.setProperty ("name", group, nullptr); node.appendChild (g, nullptr); }
    auto list = juce::StringArray::fromLines (g["tags"].toString()); list.addIfNotAlreadyThere (t); list.removeEmptyStrings();
    g.setProperty ("tags", list.joinIntoString ("\n"), nullptr);
    saveTagFile();
}

void PresetStore::replaceEverywhere (Kind k, const juce::String& oldTag, const juce::String& newTag)
{
    auto swap = [&] (juce::StringArray& list)
    {
        const int i = list.indexOf (oldTag);
        if (i < 0) return false;
        if (newTag.isEmpty() || list.contains (newTag)) list.remove (i); else list.set (i, newTag);
        return true;
    };
    for (auto& e : lists[(int) k]) if (! e.factory) { auto t = e.tags; if (swap (t)) setFileAttribute (e.file, "tags", t.joinIntoString ("\n")); }
    if (auto node = kindNode (k, false); node.isValid())
        for (auto c : node) if (c.hasType ("F")) { auto t = juce::StringArray::fromLines (c["tags"].toString()); if (swap (t)) c.setProperty ("tags", t.joinIntoString ("\n"), nullptr); }
    saveTagFile();
    rescan (k);
}

void PresetStore::removeTag (Kind k, const juce::String& group, const juce::String& tag)
{
    if (auto node = kindNode (k, false); node.isValid())
        for (auto c : node) if (c.hasType ("G") && c["name"].toString() == group)
        { auto l = juce::StringArray::fromLines (c["tags"].toString()); l.removeString (tag); c.setProperty ("tags", l.joinIntoString ("\n"), nullptr); }
    replaceEverywhere (k, group == "Unassigned" ? tag : group + "/" + tag, {});
}

void PresetStore::renameTag (Kind k, const juce::String& group, const juce::String& tag, const juce::String& newTag)
{
    const auto t = newTag.trim().removeCharacters ("/\n");
    if (t.isEmpty() || t == tag) return;
    addTag (k, group, t);
    replaceEverywhere (k, group + "/" + tag, group + "/" + t);
    removeTag (k, group, tag);
}

void PresetStore::moveTag (Kind k, const juce::String& group, const juce::String& tag, const juce::String& newGroup)
{
    if (group == newGroup) return;
    addTag (k, newGroup, tag);
    replaceEverywhere (k, group == "Unassigned" ? tag : group + "/" + tag, newGroup + "/" + tag);
    removeTag (k, group, tag);
}

void PresetStore::renameGroup (Kind k, const juce::String& group, const juce::String& newName)
{
    const auto g = newName.trim().removeCharacters ("/\n");
    if (g.isEmpty() || g == group) return;
    juce::StringArray tags;
    for (auto& x : groups (k)) if (x.name == group) { if (! x.custom) return; tags = x.tags; }
    addGroup (k, g);
    for (auto& t : tags) moveTag (k, group, t, g);
    removeGroup (k, group);
}

bool PresetStore::removeGroup (Kind k, const juce::String& group)
{
    for (auto& x : groups (k)) if (x.name == group && (! x.custom || ! x.tags.isEmpty())) return false;
    auto node = kindNode (k, false);
    for (int i = node.getNumChildren(); --i >= 0;) if (node.getChild (i).hasType ("G") && node.getChild (i)["name"].toString() == group) node.removeChild (i, nullptr);
    saveTagFile();
    return true;
}

void PresetStore::moveGroup (Kind k, const juce::String& group, int dir)
{
    auto node = kindNode (k, false);
    std::vector<int> pos; int me = -1;
    for (int i = 0; i < node.getNumChildren(); ++i) if (node.getChild (i).hasType ("G")) { if (node.getChild (i)["name"].toString() == group) me = (int) pos.size(); pos.push_back (i); }
    if (me < 0 || me + dir < 0 || me + dir >= (int) pos.size()) return;
    node.moveChild (pos[(size_t) me], pos[(size_t) (me + dir)], nullptr);
    saveTagFile();
}
