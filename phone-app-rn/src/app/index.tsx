import { Redirect } from 'expo-router';
import { needsSetup, useSnapshot } from '../clip/useClip';

/** First launch (or a missing permission or clip): setup. Otherwise the clip. */
export default function Index() {
  const snap = useSnapshot();
  return <Redirect href={needsSetup(snap) ? '/setup' : '/clip'} />;
}
