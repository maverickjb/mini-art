package android.app;

public class FragmentTransaction {
    private final FragmentManager mManager;
    Fragment mFragment;
    String mTag;

    FragmentTransaction(FragmentManager manager) {
        mManager = manager;
    }

    public FragmentTransaction add(Fragment fragment, String tag) {
        mFragment = fragment;
        mTag = tag;
        if (fragment != null) {
            fragment.mTag = tag;
        }
        return this;
    }

    public int commit() {
        mManager.commit(this);
        return 0;
    }
}
