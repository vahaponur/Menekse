#pragma once
#include <JuceHeader.h>
#include "Presets.h"

// Everything the preset browser shows: factory content plus the user's files, with tags, favourites and metadata.
// Message thread only. Files live in <data dir>/<folder of the kind>; v2 user scenes (Presets/*.menekse) are read as they are.
class PresetStore
{
public:
    struct Entry
    {
        Kind kind = Kind::Scene;
        juce::String name, author, description;
        bool factory = true;
        int index = -1;                     // factory index
        juce::File file;                    // user preset
        juce::StringArray tags;             // "Group/Tag"
        juce::String key() const { return juce::String (kindName (kind)) + "/" + name; }
    };
    struct Group { juce::String name; juce::StringArray tags; bool custom = false; juce::StringArray customTags; };

    PresetStore();
    static juce::File dataDir();
    static void setDataDirForTests (const juce::File& f);
    static juce::File folder (Kind k);
    static juce::String extension (Kind k) { return k == Kind::Scene ? ".menekse" : ".mnk"; }

    const std::vector<Entry>& entries (Kind k) const { return lists[(int) k]; }
    void rescan (Kind k);
    const Entry* find (Kind k, const juce::String& name, bool factoryToo = true) const;

    // ---- user files. `body` is what the processor captured for the kind.
    bool save (Kind k, const juce::String& name, juce::ValueTree body, const juce::StringArray& tags, const juce::String& author, const juce::String& description);
    static juce::ValueTree read (const juce::File& f);
    bool rename (const Entry& e, const juce::String& newName);
    void remove (const Entry& e);                                                   // moves the file to the trash
    int importFiles (const juce::StringArray& files, juce::StringArray& problems);    // .menekse / .mnk, copied into the right folder
    static Kind kindOf (const juce::ValueTree& body);

    // ---- metadata
    void setTags (const Entry& e, const juce::StringArray& tags);                   // factory entries: kept in the user's tag file
    void setAuthor (const Entry& e, const juce::String& a);
    void setDescription (const Entry& e, const juce::String& d);
    bool isFavorite (const Entry& e) const { return favorites.contains (favKey (e)); }
    void setFavorite (const Entry& e, bool on);

    // ---- groups and tags. Factory ones come first and stay; the user can add, rename, move and remove their own.
    std::vector<Group> groups (Kind k) const;
    void addGroup (Kind k, const juce::String& g);
    void addTag (Kind k, const juce::String& group, const juce::String& tag);
    void renameTag (Kind k, const juce::String& group, const juce::String& tag, const juce::String& newTag);
    void moveTag (Kind k, const juce::String& group, const juce::String& tag, const juce::String& newGroup);
    void removeTag (Kind k, const juce::String& group, const juce::String& tag);
    void renameGroup (Kind k, const juce::String& group, const juce::String& newName);
    bool removeGroup (Kind k, const juce::String& group);                           // only when it has no tags left
    void moveGroup (Kind k, const juce::String& group, int dir);

private:
    static juce::String favKey (const Entry& e) { return e.kind == Kind::Scene ? e.name : e.key(); }     // v2 wrote plain scene names
    void replaceEverywhere (Kind k, const juce::String& oldTag, const juce::String& newTag);            // full "Group/Tag"; empty new = remove
    juce::ValueTree kindNode (Kind k, bool create);
    void saveTagFile() const;
    std::vector<Entry> lists[numKinds];
    std::vector<Group> factoryGroups[numKinds];
    juce::StringArray favorites;
    juce::ValueTree tagFile { "TAGS" };
};
