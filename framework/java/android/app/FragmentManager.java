package android.app;

public class FragmentManager {
    private Fragment mFragment;
    private String mTag;

    public Fragment findFragmentByTag(String tag) {
        if (tag != null && tag.equals(mTag)) {
            return mFragment;
        }
        return null;
    }

    public FragmentTransaction beginTransaction() {
        return new FragmentTransaction(this);
    }

    public boolean executePendingTransactions() {
        return true;
    }

    void commit(FragmentTransaction transaction) {
        if (transaction == null) {
            return;
        }
        mFragment = transaction.mFragment;
        mTag = transaction.mTag;
    }
}
