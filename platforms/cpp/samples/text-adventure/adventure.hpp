// The rules of the adventure, apart from the window: a key, a chest, and what the three fields say.
#ifndef CMS_ADVENTURE_HPP
#define CMS_ADVENTURE_HPP

// What changed on screen; a null pointer leaves that field as it is.
struct Scene {
    const char *scene;
    const char *inventory;
    const char *status;
};

class Adventure
{
  public:
    // No constructor: the one object is static, and reset() starts a game.
    Scene reset()
    {
        has_key_ = false;
        chest_open_ = false;
        return make("A brass key lies beside a locked treasure chest.", "Inventory: empty",
                    "Take the key, then open the chest.");
    }

    Scene look() const
    {
        const char *scene = chest_open_ ? "The chest is open; the treasure is yours."
                            : has_key_  ? "You hold the key. The chest is still locked."
                                        : "A brass key lies beside a locked treasure chest.";
        return make(scene, 0, "Look describes the cave without changing your inventory.");
    }

    Scene take_key()
    {
        if (chest_open_) return make(0, 0, "The adventure is complete. Start over to play again.");
        if (has_key_) return make(0, 0, "You already have the brass key.");
        has_key_ = true;
        return make(0, "Inventory: brass key", "You picked up the brass key.");
    }

    Scene open_chest()
    {
        if (chest_open_) return make(0, 0, "The chest is already open.");
        if (!has_key_) return make(0, 0, "Locked. Take the brass key first.");
        chest_open_ = true;
        return make("The chest opens. You found the treasure!", "Inventory: treasure",
                    "You win! Start Over begins a new game.");
    }

  private:
    static Scene make(const char *scene, const char *inventory, const char *status)
    {
        Scene result = {scene, inventory, status};
        return result;
    }

    bool has_key_;
    bool chest_open_;
};

#endif
